/*
  ==============================================================================
    AuraVocal - ArtistPresets.h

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
    float retuneMs        = 4.0f;    // pitch correction time; lower is more robotic
    float formantDb       = 2.5f;    // lift around 2.8 kHz
    float doublerMix      = 0.3f;    // stereo micro-doubler level

    // CLARITY
    float highpassHz      = 250.0f;  // high-pass cutoff
    float deEssDb         = 10.0f;   // maximum sibilance reduction
    float warmthDb        = 1.5f;    // 200 Hz
    float presenceDb      = 3.5f;    // 4 kHz
    float airDb           = 5.0f;    // 11 kHz shelf
    float saturationDrive = 2.5f;    // tape drive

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
};

/** Describes one VocalDspSettings member: its saved-state name and valid range. */
struct VocalDspField
{
    const char* name;
    float VocalDspSettings::* member;
    float minimum, maximum;
};

inline constexpr std::array<VocalDspField, 17> vocalDspFields
{ {
    { "retuneMs",        &VocalDspSettings::retuneMs,        1.0f,    150.0f   },
    { "formantDb",       &VocalDspSettings::formantDb,       -6.0f,   6.0f     },
    { "doublerMix",      &VocalDspSettings::doublerMix,      0.0f,    0.7f     },
    { "highpassHz",      &VocalDspSettings::highpassHz,      20.0f,   250.0f   },
    { "deEssDb",         &VocalDspSettings::deEssDb,         0.0f,    15.0f    },
    { "warmthDb",        &VocalDspSettings::warmthDb,        -6.0f,   6.0f     },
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
    { "delayFeedback",   &VocalDspSettings::delayFeedback,   0.0f,    0.75f    }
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
      dsp:    retuneMs, formantDb, doublerMix,
              highpassHz, deEssDb, warmthDb, presenceDb, airDb, saturationDrive,
              thresholdDb, ratio, attackMs, releaseMs,
              reverbSeconds, reverbToneHz,
              delayBeats, delayFeedback
*/
inline constexpr VocalPreset presets[]
{
    //==========================================================================
    //  Hip-Hop & Trap (0-14)
    //==========================================================================
    { "Travis Scott", hipHopTrap, "Hard-tuned, wide and psychedelic with long dark ambience",
      { "autotune", "dark", "wide", "atmospheric" },
      92, 55, 65, 48, 38,
      { 2, 2.0f, 0.50f,   200, 9, 2.0f, 3.5f, 4.0f, 4.0f,   -32, 6.0f, 4, 110,   5.5f, 4200,   0.75f, 0.60f } },

    { "Future", hipHopTrap, "Gritty melodic trap with fast tuning and thick low mids",
      { "autotune", "gritty", "melodic", "trap" },
      90, 52, 68, 25, 28,
      { 2, 1.5f, 0.35f,   190, 9, 2.5f, 3.5f, 3.5f, 4.5f,   -32, 6.0f, 4, 100,   3.0f, 5000,   0.50f, 0.45f } },

    { "Drake", hipHopTrap, "Smooth, intimate and upfront with a warm low end",
      { "smooth", "intimate", "warm", "upfront" },
      45, 50, 60, 20, 18,
      { 14, 1.5f, 0.15f,   170, 9, 2.5f, 2.5f, 4.0f, 2.0f,   -30, 4.5f, 8, 150,   2.6f, 5000,   1.00f, 0.35f } },

    { "Playboi Carti", hipHopTrap, "Bright, thin and aggressive with heavy saturation",
      { "bright", "aggressive", "distorted", "rage" },
      78, 72, 72, 30, 32,
      { 3, 4.0f, 0.45f,   250, 9, -1.0f, 5.5f, 5.0f, 6.0f,   -34, 7.0f, 3, 80,   3.4f, 7000,   0.50f, 0.50f } },

    { "Lil Uzi Vert", hipHopTrap, "Sparkling, energetic hard-tuned lead with a wide double",
      { "autotune", "bright", "energetic", "wide" },
      90, 65, 65, 32, 30,
      { 2, 3.5f, 0.50f,   230, 10, 0.0f, 4.5f, 6.0f, 3.5f,   -32, 6.0f, 4, 100,   3.4f, 7500,   0.50f, 0.50f } },

    { "Kendrick Lamar", hipHopTrap, "Dry, articulate and punchy with forward mids",
      { "dry", "punchy", "articulate", "rap" },
      12, 62, 70, 10, 8,
      { 45, 2.0f, 0.10f,   200, 9, 1.0f, 5.0f, 3.0f, 3.5f,   -32, 6.0f, 9, 90,   1.6f, 5500,   0.50f, 0.25f } },

    { "Post Malone", hipHopTrap, "Shimmering tuned vibrato in a large, airy hall",
      { "melodic", "airy", "spacious", "autotune" },
      72, 52, 62, 45, 25,
      { 7, 2.0f, 0.45f,   180, 9, 2.0f, 3.0f, 5.5f, 2.5f,   -31, 5.0f, 6, 140,   4.8f, 6500,   0.75f, 0.45f } },

    { "Juice WRLD", hipHopTrap, "Emotional melodic rap with clear tuning and echo",
      { "emotional", "melodic", "autotune", "emo rap" },
      78, 58, 64, 30, 28,
      { 5, 3.0f, 0.35f,   210, 9, 1.0f, 4.5f, 4.5f, 3.0f,   -31, 5.5f, 5, 120,   3.4f, 6200,   0.50f, 0.48f } },

    { "Gunna", hipHopTrap, "Silky, relaxed tuning with a clean, controlled top",
      { "smooth", "autotune", "clean", "melodic" },
      82, 55, 66, 20, 24,
      { 4, 1.5f, 0.30f,   190, 11, 1.5f, 3.0f, 5.0f, 2.0f,   -32, 5.5f, 5, 120,   2.6f, 5800,   0.50f, 0.40f } },

    { "Young Thug", hipHopTrap, "Elastic, bright hard tune with lively echoes",
      { "autotune", "bright", "expressive", "trap" },
      88, 60, 66, 28, 35,
      { 3, 3.5f, 0.40f,   220, 9, 0.5f, 4.5f, 5.0f, 3.5f,   -32, 6.0f, 4, 100,   3.2f, 6800,   0.75f, 0.50f } },

    { "Lil Baby", hipHopTrap, "Tight, crisp and consistent for fast flows",
      { "crisp", "tight", "trap", "autotune" },
      76, 62, 72, 14, 18,
      { 4, 2.5f, 0.25f,   220, 10, 0.5f, 4.5f, 4.5f, 3.0f,   -33, 6.5f, 3, 80,   2.0f, 6000,   0.50f, 0.35f } },

    { "21 Savage", hipHopTrap, "Deep, close and menacing with very little space",
      { "dark", "dry", "close", "trap" },
      40, 42, 66, 12, 14,
      { 15, 0.5f, 0.15f,   140, 8, 3.5f, 2.5f, 1.5f, 3.0f,   -32, 5.5f, 6, 120,   2.2f, 3800,   0.50f, 0.35f } },

    { "Kanye West", hipHopTrap, "Bold, crunchy and wide with an obvious tuned edge",
      { "bold", "distorted", "autotune", "experimental" },
      70, 58, 74, 28, 22,
      { 3, 2.5f, 0.40f,   180, 8, 2.0f, 4.0f, 3.0f, 5.5f,   -34, 7.0f, 5, 110,   3.8f, 5200,   1.00f, 0.45f } },

    { "Eminem", hipHopTrap, "Sharp, aggressive and dry with maximum intelligibility",
      { "aggressive", "dry", "sharp", "rap" },
      8, 70, 76, 8, 10,
      { 60, 2.5f, 0.25f,   220, 10, 0.5f, 6.0f, 3.5f, 3.5f,   -34, 7.0f, 3, 70,   1.4f, 6000,   0.50f, 0.25f } },

    { "Tyler the Creator", hipHopTrap, "Raw, deep and lo-fi with warm tape colour",
      { "raw", "lo-fi", "warm", "dark" },
      15, 45, 64, 18, 14,
      { 50, 0.0f, 0.20f,   120, 7, 4.0f, 2.0f, 0.5f, 5.0f,   -31, 5.0f, 10, 140,   2.2f, 3600,   0.50f, 0.35f } },

    //==========================================================================
    //  R&B & Soul (15-26)
    //==========================================================================
    { "The Weeknd", rnbSoul, "Glossy falsetto with a long plate and 80s echo",
      { "glossy", "falsetto", "spacious", "80s" },
      55, 62, 62, 46, 32,
      { 9, 3.0f, 0.35f,   210, 11, 0.5f, 4.0f, 6.5f, 2.0f,   -31, 5.0f, 6, 130,   4.8f, 7000,   0.75f, 0.50f } },

    { "SZA", rnbSoul, "Breathy and textured with soft highs and a hazy room",
      { "breathy", "textured", "hazy", "alt R&B" },
      38, 52, 58, 32, 20,
      { 18, 1.5f, 0.35f,   190, 10, 1.5f, 3.0f, 5.5f, 2.5f,   -30, 4.5f, 8, 150,   3.4f, 5200,   0.50f, 0.40f } },

    { "Frank Ocean", rnbSoul, "Intimate, natural and warm with a gentle hall",
      { "intimate", "natural", "warm", "alt R&B" },
      25, 42, 50, 30, 15,
      { 30, 0.5f, 0.25f,   140, 8, 2.5f, 2.0f, 3.5f, 3.0f,   -28, 3.5f, 12, 180,   3.8f, 4500,   1.00f, 0.40f } },

    { "Bryson Tiller", rnbSoul, "Moody trap-soul with a dark, close lead",
      { "trap soul", "moody", "dark", "smooth" },
      60, 48, 62, 28, 25,
      { 8, 1.0f, 0.30f,   170, 10, 2.5f, 2.5f, 3.5f, 2.5f,   -31, 5.0f, 6, 130,   3.2f, 4400,   0.75f, 0.45f } },

    { "Chris Brown", rnbSoul, "Polished, bright and wide modern R&B lead",
      { "polished", "bright", "wide", "modern" },
      65, 66, 68, 24, 20,
      { 6, 2.5f, 0.40f,   220, 11, 1.0f, 4.5f, 6.0f, 2.0f,   -32, 5.5f, 5, 110,   2.8f, 7000,   0.50f, 0.38f } },

    { "Brent Faiyaz", rnbSoul, "Velvety, understated and dark with soft tape",
      { "velvety", "dark", "understated", "warm" },
      30, 42, 55, 26, 16,
      { 25, 0.5f, 0.30f,   150, 9, 3.0f, 1.5f, 2.5f, 3.5f,   -29, 4.0f, 10, 170,   2.8f, 4000,   0.50f, 0.38f } },

    { "Summer Walker", rnbSoul, "Soft, breathy and close with a dreamy tail",
      { "breathy", "soft", "dreamy", "close" },
      42, 50, 60, 34, 18,
      { 16, 1.0f, 0.30f,   190, 11, 2.0f, 2.0f, 5.5f, 2.0f,   -32, 4.5f, 7, 160,   3.6f, 5200,   0.75f, 0.40f } },

    { "Daniel Caesar", rnbSoul, "Organic, soulful falsetto in a church-like space",
      { "organic", "soulful", "falsetto", "spacious" },
      15, 42, 46, 38, 10,
      { 45, 1.0f, 0.20f,   160, 8, 2.0f, 2.5f, 3.5f, 2.5f,   -27, 3.0f, 14, 200,   4.6f, 5000,   1.00f, 0.35f } },

    { "H.E.R.", rnbSoul, "Rich, natural and detailed with a smooth plate",
      { "rich", "natural", "detailed", "soul" },
      22, 50, 54, 26, 12,
      { 35, 1.5f, 0.15f,   170, 9, 2.0f, 3.0f, 4.5f, 2.0f,   -29, 4.0f, 10, 160,   2.8f, 6000,   0.75f, 0.35f } },

    { "Khalid", rnbSoul, "Laid-back baritone warmth with an open, airy reverb",
      { "laid-back", "warm", "baritone", "airy" },
      40, 46, 54, 34, 20,
      { 18, 1.0f, 0.30f,   130, 8, 2.0f, 3.0f, 4.5f, 2.0f,   -29, 4.0f, 9, 160,   3.8f, 5800,   0.75f, 0.42f } },

    { "Partynextdoor", rnbSoul, "Nocturnal, tuned and smoky with deep echoes",
      { "nocturnal", "autotune", "smoky", "dark" },
      75, 46, 62, 38, 34,
      { 5, 1.0f, 0.40f,   180, 9, 2.0f, 2.0f, 3.0f, 3.0f,   -31, 5.0f, 6, 130,   4.2f, 3900,   0.75f, 0.55f } },

    { "Usher", rnbSoul, "Classic smooth R&B with silky highs and tight control",
      { "classic", "silky", "smooth", "polished" },
      35, 58, 60, 24, 16,
      { 16, 2.0f, 0.25f,   190, 11, 1.5f, 3.5f, 5.5f, 1.8f,   -30, 4.5f, 7, 140,   2.6f, 6800,   0.50f, 0.35f } },

    //==========================================================================
    //  Global Pop (27-44)
    //==========================================================================
    { "Ariana Grande", globalPop, "Airy, glossy soprano with lush width and shine",
      { "airy", "glossy", "soprano", "lush" },
      48, 64, 60, 36, 18,
      { 10, 2.0f, 0.40f,   230, 12, 0.5f, 3.0f, 7.5f, 1.5f,   -31, 4.5f, 6, 130,   3.6f, 8000,   0.50f, 0.38f } },

    { "Billie Eilish", globalPop, "Whisper-close, warm and detailed with heavy control",
      { "whisper", "close", "intimate", "dark pop" },
      25, 46, 74, 16, 10,
      { 30, 0.0f, 0.45f,   110, 13, 3.0f, 1.5f, 5.0f, 2.0f,   -38, 6.0f, 5, 160,   2.4f, 4500,   0.50f, 0.35f } },

    { "Justin Bieber", globalPop, "Clean, soft and modern with a smooth bright top",
      { "clean", "modern", "smooth", "bright" },
      58, 60, 64, 24, 20,
      { 8, 2.0f, 0.30f,   200, 11, 1.0f, 3.5f, 6.0f, 1.8f,   -32, 5.0f, 5, 120,   2.8f, 7000,   0.50f, 0.38f } },

    { "Dua Lipa", globalPop, "Confident, solid disco-pop lead with a tight plate",
      { "disco pop", "confident", "punchy", "polished" },
      45, 62, 68, 20, 18,
      { 11, 2.0f, 0.30f,   180, 10, 2.0f, 4.0f, 5.0f, 2.8f,   -32, 5.5f, 6, 100,   2.0f, 6800,   0.50f, 0.35f } },

    { "Taylor Swift", globalPop, "Clear storytelling vocal, natural and upfront",
      { "clear", "natural", "storytelling", "upfront" },
      35, 58, 60, 24, 14,
      { 18, 1.8f, 0.25f,   190, 10, 1.5f, 3.5f, 5.0f, 1.8f,   -30, 4.5f, 7, 130,   2.8f, 6500,   0.50f, 0.35f } },

    { "Sabrina Carpenter", globalPop, "Sweet, light and breathy with retro-pop polish",
      { "sweet", "breathy", "retro", "light" },
      42, 62, 62, 26, 14,
      { 13, 2.0f, 0.35f,   220, 12, 1.0f, 3.0f, 6.5f, 2.2f,   -32, 4.8f, 6, 130,   2.6f, 7500,   0.50f, 0.32f } },

    { "Harry Styles", globalPop, "Vintage warmth with a roomy plate and soft slap",
      { "vintage", "warm", "roomy", "soft rock" },
      18, 48, 56, 28, 22,
      { 40, 1.0f, 0.25f,   150, 8, 2.5f, 3.0f, 3.0f, 3.8f,   -29, 4.0f, 10, 150,   2.8f, 5200,   0.25f, 0.30f } },

    { "Bruno Mars", globalPop, "Bright, powerful funk-soul lead with retro grit",
      { "powerful", "funk", "retro", "bright" },
      20, 60, 66, 20, 14,
      { 32, 2.5f, 0.20f,   190, 9, 1.5f, 4.5f, 4.0f, 3.8f,   -31, 5.0f, 8, 100,   2.0f, 6200,   0.25f, 0.30f } },

    { "Adele", globalPop, "Full-bodied, dynamic ballad voice in a rich hall",
      { "powerful", "ballad", "full", "natural" },
      8, 46, 50, 36, 8,
      { 70, 1.5f, 0.10f,   130, 8, 2.5f, 3.0f, 3.5f, 2.5f,   -27, 3.5f, 14, 200,   4.4f, 5800,   1.00f, 0.30f } },

    { "Ed Sheeran", globalPop, "Honest acoustic-pop vocal, warm and close",
      { "acoustic", "honest", "warm", "close" },
      22, 52, 56, 20, 12,
      { 32, 1.5f, 0.20f,   170, 9, 2.0f, 3.5f, 4.0f, 1.8f,   -29, 4.0f, 9, 140,   2.4f, 5800,   0.50f, 0.32f } },

    { "Olivia Rodrigo", globalPop, "Raw, emotional pop-rock with an edgy midrange",
      { "raw", "emotional", "pop rock", "edgy" },
      25, 58, 68, 24, 14,
      { 26, 2.5f, 0.30f,   180, 9, 1.0f, 4.5f, 4.0f, 4.2f,   -33, 5.5f, 6, 110,   2.8f, 6000,   0.50f, 0.35f } },

    { "Charlie Puth", globalPop, "Precise, pristine studio-pop with tight tuning",
      { "precise", "pristine", "clean", "modern" },
      62, 66, 66, 20, 18,
      { 7, 2.0f, 0.30f,   210, 11, 0.5f, 4.0f, 6.0f, 1.2f,   -32, 5.0f, 5, 110,   2.2f, 7500,   0.50f, 0.35f } },

    { "Doja Cat", globalPop, "Versatile rap-pop vocal, crisp, playful and forward",
      { "playful", "crisp", "versatile", "forward" },
      52, 66, 70, 18, 18,
      { 9, 3.0f, 0.35f,   220, 11, 0.5f, 5.0f, 5.5f, 2.8f,   -33, 6.0f, 4, 90,   2.2f, 7000,   0.50f, 0.35f } },

    { "Rihanna", globalPop, "Bold, edgy midrange with a wide, glossy finish",
      { "bold", "edgy", "glossy", "wide" },
      50, 62, 68, 26, 24,
      { 9, 3.5f, 0.40f,   190, 10, 1.5f, 4.5f, 4.5f, 3.0f,   -32, 5.5f, 5, 110,   3.0f, 6500,   0.75f, 0.42f } },

    { "Beyonc\xC3\xA9", globalPop, "Commanding, rich and detailed with polished power",
      { "commanding", "rich", "powerful", "polished" },
      20, 60, 62, 26, 14,
      { 34, 2.5f, 0.25f,   180, 10, 2.0f, 4.0f, 5.0f, 2.2f,   -30, 4.5f, 8, 130,   3.0f, 6800,   0.75f, 0.35f } },

    { "Shawn Mendes", globalPop, "Warm, breathy male pop with an open acoustic space",
      { "warm", "breathy", "acoustic", "open" },
      32, 54, 58, 28, 16,
      { 22, 1.5f, 0.28f,   170, 9, 1.8f, 3.5f, 5.0f, 2.0f,   -30, 4.5f, 8, 140,   3.2f, 6200,   0.50f, 0.36f } },

    { "Miley Cyrus", globalPop, "Husky, gritty pop-rock lead with tape attitude",
      { "husky", "gritty", "pop rock", "bold" },
      18, 54, 66, 26, 16,
      { 36, 2.0f, 0.22f,   160, 8, 2.5f, 4.0f, 3.0f, 4.5f,   -32, 5.0f, 8, 120,   3.0f, 5400,   0.50f, 0.35f } },

    { "Lady Gaga", globalPop, "Theatrical, powerful dance-pop with a grand space",
      { "theatrical", "powerful", "dance pop", "dramatic" },
      40, 60, 66, 34, 22,
      { 14, 3.0f, 0.38f,   190, 9, 1.5f, 4.5f, 4.5f, 3.2f,   -32, 5.5f, 6, 110,   4.0f, 6500,   0.50f, 0.42f } },

    //==========================================================================
    //  OPM Hip-Hop & Pinoy Trap (45-59)
    //==========================================================================
    { "Flow G", opmHipHop, "Crisp, bright and punchy for rapid-fire flows",
      { "opm", "pinoy rap", "crisp", "fast flow" },
      45, 72, 76, 12, 16,
      { 9, 3.0f, 0.25f,   230, 11, 0.5f, 5.5f, 6.5f, 2.8f,   -34, 7.0f, 3, 65,   1.8f, 7000,   0.50f, 0.30f } },

    { "Skusta Clee", opmHipHop, "Melodic auto-tune with warm low mids and emotional echo",
      { "opm", "pinoy trap", "autotune", "warm" },
      85, 48, 64, 30, 28,
      { 3, 1.5f, 0.35f,   150, 9, 3.5f, 3.0f, 3.5f, 2.8f,   -31, 5.0f, 5, 130,   3.4f, 5200,   0.75f, 0.48f } },

    { "Al James", opmHipHop, "Laid-back tuned melodies, warm, smooth and hazy",
      { "opm", "pinoy rap", "laid-back", "warm" },
      68, 44, 58, 26, 22,
      { 7, 0.8f, 0.30f,   140, 9, 3.5f, 2.0f, 3.0f, 2.8f,   -30, 4.5f, 8, 150,   3.0f, 4600,   0.75f, 0.42f } },

    { "Uncle Dags", opmHipHop, "Relaxed, smoky lead with warm tape and gentle tuning",
      { "opm", "pinoy rap", "chill", "smoky" },
      52, 44, 58, 24, 20,
      { 12, 0.5f, 0.28f,   140, 8, 3.0f, 2.2f, 2.5f, 3.4f,   -30, 4.5f, 8, 150,   2.8f, 4300,   0.50f, 0.42f } },

    { "Karencitta", opmHipHop, "Confident, bright bilingual rap-pop with a glossy edge",
      { "opm", "bisaya", "rap pop", "confident" },
      55, 66, 68, 18, 20,
      { 8, 3.0f, 0.32f,   220, 11, 0.8f, 4.8f, 5.5f, 2.6f,   -32, 5.5f, 4, 95,   2.2f, 6800,   0.50f, 0.36f } },

    { "Shanti Dope", opmHipHop, "Gritty, dark and rhythmic with a tight, dry centre",
      { "opm", "pinoy rap", "gritty", "dark" },
      32, 54, 70, 14, 16,
      { 20, 1.5f, 0.22f,   180, 9, 2.5f, 4.0f, 2.5f, 4.2f,   -33, 6.0f, 5, 90,   2.0f, 4600,   0.50f, 0.36f } },

    { "Gloc-9", opmHipHop, "Dry, fast and highly intelligible storytelling rap",
      { "opm", "pinoy rap", "storytelling", "fast flow" },
      6, 66, 74, 8, 6,
      { 70, 2.5f, 0.10f,   210, 10, 1.0f, 5.5f, 3.5f, 2.6f,   -33, 6.5f, 3, 65,   1.4f, 5800,   0.50f, 0.22f } },

    { "Loonie", opmHipHop, "Battle-rap clarity with hard mids and no frills",
      { "opm", "pinoy rap", "battle rap", "dry" },
      4, 62, 72, 7, 6,
      { 80, 2.2f, 0.10f,   190, 9, 1.8f, 5.0f, 2.5f, 3.4f,   -32, 6.0f, 6, 75,   1.3f, 5000,   0.50f, 0.22f } },

    { "Abra", opmHipHop, "Sharp, polished speed-rap with a bright pop finish",
      { "opm", "pinoy rap", "polished", "fast flow" },
      22, 68, 72, 14, 12,
      { 28, 2.8f, 0.24f,   220, 11, 0.5f, 5.2f, 5.0f, 2.2f,   -33, 6.2f, 3, 70,   1.8f, 6800,   0.50f, 0.28f } },

    { "Hev Abi", opmHipHop, "Intimate, moody melodic rap with a soft dark space",
      { "opm", "pinoy trap", "moody", "r&b rap" },
      70, 46, 62, 28, 24,
      { 6, 0.8f, 0.34f,   150, 10, 2.8f, 2.2f, 3.5f, 2.6f,   -32, 5.0f, 6, 140,   3.0f, 4200,   0.75f, 0.45f } },

    { "Matthaios", opmHipHop, "Catchy, clean melodic rap with airy tuning",
      { "opm", "pinoy rap", "melodic", "catchy" },
      74, 58, 62, 26, 24,
      { 5, 2.0f, 0.36f,   190, 10, 1.5f, 3.5f, 5.2f, 2.0f,   -31, 5.0f, 5, 120,   2.8f, 6400,   0.50f, 0.42f } },

    { "Because", opmHipHop, "Smooth romantic rap, soft-edged and close",
      { "opm", "pinoy rap", "romantic", "smooth" },
      58, 48, 58, 26, 18,
      { 10, 1.2f, 0.28f,   150, 10, 2.5f, 2.5f, 4.0f, 2.0f,   -30, 4.5f, 7, 145,   3.0f, 5200,   0.50f, 0.40f } },

    { "Nik Makino", opmHipHop, "Hard-tuned modern trap with a loud, bright front",
      { "opm", "pinoy trap", "autotune", "bright" },
      84, 62, 72, 20, 24,
      { 3, 3.0f, 0.38f,   210, 10, 1.0f, 4.8f, 4.8f, 3.4f,   -33, 6.5f, 4, 90,   2.4f, 6200,   0.50f, 0.42f } },

    { "O Side Mafia", opmHipHop, "Raw, heavy street trap with distortion and short echo",
      { "opm", "pinoy trap", "raw", "street" },
      72, 56, 76, 16, 22,
      { 4, 1.8f, 0.34f,   180, 8, 2.2f, 4.5f, 2.5f, 5.6f,   -35, 7.5f, 4, 85,   2.2f, 4400,   0.50f, 0.44f } },

    { "Ex Battalion", opmHipHop, "Big, tuned group-hook sound, wide and energetic",
      { "opm", "pinoy trap", "group", "hook" },
      80, 60, 70, 26, 26,
      { 4, 2.5f, 0.55f,   200, 10, 1.5f, 4.2f, 5.0f, 3.0f,   -32, 6.0f, 5, 100,   3.0f, 6200,   0.75f, 0.45f } },

    //==========================================================================
    //  OPM Pop, R&B & Hugot (60-72)
    //==========================================================================
    { "Arthur Nery", opmPop, "Velvety R&B falsetto in a lush, emotional hall",
      { "opm", "hugot", "r&b", "lush" },
      32, 48, 56, 48, 16,
      { 22, 1.0f, 0.30f,   160, 11, 2.5f, 2.2f, 4.8f, 2.0f,   -30, 4.2f, 9, 170,   5.6f, 5200,   0.75f, 0.42f } },

    { "Zack Tabudlo", opmPop, "Modern, tender pop-R&B with a clean airy top",
      { "opm", "hugot", "pop", "tender" },
      46, 58, 60, 34, 18,
      { 13, 2.0f, 0.32f,   190, 11, 1.5f, 3.2f, 5.8f, 1.8f,   -31, 4.6f, 7, 140,   3.8f, 6400,   0.50f, 0.38f } },

    { "Adie", opmPop, "Gentle, warm love-song vocal with a soft plate",
      { "opm", "hugot", "soft", "acoustic" },
      30, 50, 54, 34, 14,
      { 26, 1.2f, 0.25f,   160, 10, 2.2f, 2.5f, 4.5f, 1.6f,   -29, 4.0f, 10, 165,   3.8f, 5500,   0.75f, 0.36f } },

    { "Moira Dela Torre", opmPop, "Fragile, breathy ballad voice in a long emotional hall",
      { "opm", "hugot", "ballad", "breathy" },
      18, 50, 58, 52, 10,
      { 42, 0.8f, 0.20f,   170, 12, 1.8f, 2.0f, 6.2f, 1.3f,   -32, 4.0f, 9, 190,   6.2f, 5600,   1.00f, 0.35f } },

    { "Ben&Ben", opmPop, "Organic folk-pop warmth with an open, wide chorus feel",
      { "opm", "folk pop", "organic", "harmonies" },
      15, 48, 50, 36, 10,
      { 48, 1.5f, 0.45f,   150, 8, 2.2f, 3.0f, 3.8f, 1.8f,   -28, 3.5f, 12, 170,   4.0f, 5800,   0.75f, 0.32f } },

    { "SB19", opmPop, "Crisp P-pop power with bright air and punchy control",
      { "opm", "p-pop", "crisp", "punchy" },
      56, 70, 74, 22, 18,
      { 8, 3.0f, 0.42f,   220, 11, 0.8f, 5.0f, 7.0f, 2.4f,   -33, 6.5f, 4, 80,   2.4f, 7800,   0.50f, 0.34f } },

    { "BINI", opmPop, "Sweet, sparkling P-pop vocal, light, wide and glossy",
      { "opm", "p-pop", "sweet", "glossy" },
      60, 68, 66, 24, 16,
      { 8, 2.5f, 0.46f,   240, 13, 0.0f, 3.8f, 7.5f, 1.5f,   -32, 5.5f, 5, 100,   2.6f, 8500,   0.50f, 0.34f } },

    { "Morissette", opmPop, "Soaring diva power with clarity and a grand hall",
      { "opm", "powerful", "belting", "diva" },
      12, 58, 58, 40, 12,
      { 55, 2.8f, 0.15f,   190, 11, 1.5f, 3.0f, 5.5f, 1.5f,   -29, 4.5f, 8, 160,   4.8f, 6800,   0.75f, 0.34f } },

    { "KZ Tandingan", opmPop, "Soulful, textured and agile with jazzy warmth",
      { "opm", "soulful", "textured", "powerful" },
      12, 54, 58, 28, 12,
      { 55, 2.2f, 0.16f,   170, 9, 2.4f, 3.8f, 3.8f, 3.0f,   -30, 4.5f, 9, 140,   3.0f, 5600,   0.50f, 0.34f } },

    { "Juan Karlos", opmPop, "Raw, deep and dramatic band ballad with tape grit",
      { "opm", "hugot", "raw", "band" },
      10, 44, 58, 40, 12,
      { 60, 1.5f, 0.15f,   120, 7, 3.2f, 3.4f, 2.0f, 4.0f,   -30, 4.5f, 11, 165,   5.0f, 4500,   1.00f, 0.38f } },

    { "Unique Salonga", opmPop, "Vintage, eerie art-pop with dark tape and deep space",
      { "opm", "vintage", "art pop", "indie" },
      8, 42, 54, 44, 24,
      { 70, 0.5f, 0.30f,   150, 7, 2.8f, 2.5f, 0.0f, 4.8f,   -29, 4.0f, 12, 170,   4.8f, 3400,   0.25f, 0.45f } },

    { "James Reid", opmPop, "Sleek, breathy alt-R&B with modern width",
      { "opm", "r&b", "sleek", "modern" },
      54, 56, 62, 30, 24,
      { 10, 1.5f, 0.42f,   180, 11, 1.5f, 2.8f, 5.5f, 2.2f,   -32, 5.0f, 6, 130,   3.4f, 5800,   0.75f, 0.44f } },

    { "Nadine Lustre", opmPop, "Cool, airy electro-R&B with a dreamy wide finish",
      { "opm", "r&b", "dreamy", "airy" },
      48, 58, 62, 36, 26,
      { 12, 1.5f, 0.46f,   210, 12, 1.2f, 2.5f, 6.5f, 1.8f,   -32, 4.8f, 6, 140,   4.0f, 6200,   0.75f, 0.46f } },

    //==========================================================================
    //  K-Pop, Latin, Afrobeats & Rock (73-84)
    //==========================================================================
    { "Jungkook (BTS)", globalMix, "Silky, precise K-pop tenor with a clean bright sheen",
      { "k-pop", "silky", "precise", "bright" },
      55, 66, 66, 24, 18,
      { 8, 2.2f, 0.32f,   210, 12, 1.0f, 4.0f, 6.8f, 1.6f,   -32, 5.5f, 5, 105,   2.6f, 7600,   0.50f, 0.36f } },

    { "Jennie (BLACKPINK)", globalMix, "Chic, close rap-vocal blend with attitude and gloss",
      { "k-pop", "chic", "rap pop", "glossy" },
      54, 66, 70, 18, 18,
      { 9, 3.0f, 0.36f,   220, 12, 0.8f, 4.4f, 6.2f, 2.5f,   -34, 6.0f, 4, 95,   2.2f, 7000,   0.50f, 0.36f } },

    { "NewJeans", globalMix, "Soft, youthful and airy with a light Y2K haze",
      { "k-pop", "soft", "airy", "y2k" },
      46, 58, 60, 26, 14,
      { 13, 1.0f, 0.42f,   220, 12, 1.0f, 2.0f, 6.5f, 1.4f,   -32, 4.5f, 7, 140,   2.8f, 6600,   0.50f, 0.34f } },

    { "Bad Bunny", globalMix, "Deep, tuned reggaeton baritone, thick and forward",
      { "latin", "reggaeton", "autotune", "deep" },
      76, 52, 70, 22, 24,
      { 4, 1.5f, 0.34f,   130, 9, 2.8f, 4.0f, 3.0f, 3.4f,   -33, 6.0f, 5, 105,   2.8f, 5000,   0.75f, 0.44f } },

    { "Peso Pluma", globalMix, "Raspy, nasal corridos lead, dry, bright and raw",
      { "latin", "corridos", "raspy", "raw" },
      30, 58, 64, 16, 10,
      { 20, 3.5f, 0.15f,   200, 8, 1.0f, 4.8f, 3.5f, 3.2f,   -31, 5.0f, 7, 100,   2.0f, 5800,   0.50f, 0.28f } },

    { "Karol G", globalMix, "Smooth, bright reggaeton-pop with tropical echo",
      { "latin", "reggaeton", "smooth", "bright" },
      66, 62, 66, 26, 26,
      { 6, 2.2f, 0.38f,   210, 11, 1.2f, 3.8f, 6.0f, 2.0f,   -32, 5.5f, 5, 110,   2.8f, 6800,   0.75f, 0.44f } },

    { "Burna Boy", globalMix, "Rich, warm Afro-fusion voice with rhythmic delay",
      { "afrobeats", "afro-fusion", "warm", "rich" },
      42, 50, 60, 24, 28,
      { 14, 1.8f, 0.28f,   140, 8, 3.0f, 3.5f, 3.2f, 3.0f,   -30, 4.8f, 8, 125,   2.8f, 5400,   0.75f, 0.48f } },

    { "Rema", globalMix, "Light, melodic Afro-rave lead, tuned, bright and bouncy",
      { "afrobeats", "afro-rave", "melodic", "autotune" },
      72, 60, 64, 26, 30,
      { 5, 2.8f, 0.40f,   200, 10, 1.0f, 4.0f, 5.5f, 2.2f,   -31, 5.2f, 5, 110,   3.0f, 6600,   0.75f, 0.50f } },

    { "Tyla", globalMix, "Silky amapiano-pop vocal, breathy, smooth and wide",
      { "afrobeats", "amapiano", "silky", "breathy" },
      50, 60, 62, 30, 22,
      { 11, 1.5f, 0.42f,   210, 12, 1.5f, 2.8f, 6.5f, 1.6f,   -32, 5.0f, 6, 130,   3.2f, 6600,   0.75f, 0.42f } },

    { "Paramore", globalMix, "Energetic, cutting pop-punk power with bright grit",
      { "rock", "pop punk", "energetic", "cutting" },
      18, 64, 74, 18, 12,
      { 32, 3.0f, 0.26f,   200, 9, 0.8f, 5.5f, 4.2f, 4.2f,   -33, 7.0f, 5, 80,   2.2f, 6400,   0.50f, 0.30f } },

    { "Linkin Park", globalMix, "Heavy, saturated and compressed for screams and hooks",
      { "rock", "nu metal", "heavy", "distorted" },
      22, 62, 82, 20, 14,
      { 26, 2.8f, 0.38f,   180, 8, 1.8f, 5.8f, 3.0f, 6.2f,   -36, 8.5f, 4, 70,   2.6f, 5400,   0.50f, 0.34f } },

    { "Coldplay", globalMix, "Soft falsetto and anthemic space with flowing echoes",
      { "rock", "anthemic", "falsetto", "spacious" },
      16, 48, 54, 44, 30,
      { 44, 1.5f, 0.32f,   150, 8, 2.0f, 2.8f, 4.5f, 2.0f,   -29, 4.0f, 10, 165,   5.2f, 6000,   0.75f, 0.52f } },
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
