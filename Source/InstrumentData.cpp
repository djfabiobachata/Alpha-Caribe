#include "InstrumentData.h"
#include <array>

namespace Caribe
{
juce::StringArray genreNames() { return { "Salsa", "Bachata", "Merengue" }; }

juce::StringArray instrumentNames()
{
    // ASCII on purpose: some hosts display parameter strings with a limited charset.
    return { "Lead Vocal", "Backing Vocals (Coro)", "Piano", "Electric Bass", "Baby Bass / Upright",
             "Congas", "Bongo", "Campana (Bell)", "Timbales", "Clave", "Maracas", "Guiro", "Guira", "Tambora",
             "Trumpets", "Trombones", "Saxophones", "Flute", "Violins / Strings", "Tres / Cuatro",
             "Requinto (Lead Guitar)", "Segunda (Rhythm Guitar)", "Accordion", "Keys / Synth Pads",
             "Drum Kit", "808 / Electronic Kick", "Electric Guitar" };
}

juce::String shortName (int i)
{
    static const char* names[numInstruments] = {
        "VOX", "CORO", "PNO", "BASS", "BBASS", "CONG", "BONG", "BELL", "TIMB", "CLAV", "MARA", "GUIRO", "GUIRA",
        "TAMB", "TPT", "TBN", "SAX", "FLT", "STR", "TRES", "REQ", "SEG", "ACC", "KEYS", "KIT", "808", "EGTR" };
    return juce::isPositiveAndBelow (i, (int) numInstruments) ? names[i] : "?";
}

//==============================================================================
// Base processing presets (genre independent starting points).
// Thresholds assume the track peaks around -10 dBFS after the INPUT knob.
//   thr   ratio atk   rel   mk   mix |  hpf  lsF  lsG   p1F  p1G  p1Q  p2F   p2G  p2Q  hsF   hsG  lpf   | sat drv mix
static const std::array<Preset, numInstruments> basePresets {{
    { -20, 3.5f,  5,  80, 4,   100,   90, 200, -1.5f, 350, -2.5f, 1.2f, 3200,  2.0f, 1.0f, 10000,  3.0f, 20000, Tube, 4, 35 }, // Lead vocal
    { -22, 4.0f,  8, 100, 4,   100,  150, 250, -2.0f, 400, -3.0f, 1.0f, 2500,  1.0f, 0.9f,  9000,  2.0f, 18000, Tape, 3, 30 }, // Coro
    { -18, 2.5f, 15, 120, 2,   100,   70, 150, -1.0f, 300, -2.5f, 0.9f, 2800,  2.0f, 0.8f,  9000,  2.0f, 20000, Tape, 3, 30 }, // Piano
    { -18, 4.0f, 10, 120, 3,   100,   35,  80,  2.0f, 250, -3.0f, 1.0f,  800,  2.0f, 1.2f,  4000, -2.0f,  8000, Tube, 6, 40 }, // E-Bass
    { -20, 4.0f, 15, 150, 3,   100,   40,  90,  2.5f, 300, -3.0f, 1.0f, 1200,  2.0f, 1.0f,  5000, -1.0f,  9000, Tape, 5, 40 }, // Baby bass
    { -16, 3.0f, 10,  90, 2,   100,   80, 200,  1.5f, 500, -2.5f, 1.2f, 4500,  2.5f, 1.0f, 10000,  1.0f, 18000, Tape, 3, 25 }, // Congas
    { -16, 3.0f,  8,  70, 2,   100,  150, 300,  1.0f, 600, -2.0f, 1.2f, 5000,  3.0f, 1.0f, 11000,  2.0f, 20000, Tape, 2, 20 }, // Bongo
    { -14, 2.5f,  5,  60, 1,   100,  300, 400,  0.0f, 900, -2.0f, 1.5f, 3000, -2.0f, 2.0f,  9000, -1.0f, 16000, Clip, 2, 15 }, // Campana
    { -16, 3.0f,  5,  80, 2,   100,  100, 250,  1.5f, 500, -2.0f, 1.2f, 4000,  2.0f, 1.0f, 10000,  2.0f, 20000, Tape, 4, 30 }, // Timbales
    { -14, 2.0f,  3,  50, 1,   100,  400, 600,  0.0f,1200, -2.0f, 1.5f, 3000,  1.0f, 1.0f,  9000, -1.0f, 15000, Tape, 0,  0 }, // Clave
    { -18, 2.5f,  3,  60, 1,   100,  500, 600,  0.0f,2500, -1.5f, 1.0f, 6000,  1.5f, 0.8f, 10000,  1.0f, 18000, Tape, 0,  0 }, // Maracas
    { -18, 2.5f,  5,  70, 1,   100,  300, 500,  0.0f,1500, -2.0f, 1.2f, 5000,  2.0f, 1.0f, 10000,  1.0f, 17000, Tape, 0,  0 }, // Guiro
    { -16, 3.0f,  3,  60, 1,   100,  400, 600,  0.0f,2500, -2.5f, 1.5f, 7000,  1.5f, 1.0f, 11000,  1.0f, 18000, Tape, 0,  0 }, // Guira
    { -16, 3.5f,  8,  90, 2,   100,   50, 100,  2.5f, 400, -3.0f, 1.0f, 2500,  2.0f, 1.0f,  8000,  1.0f, 18000, Tube, 5, 35 }, // Tambora
    { -18, 3.0f, 10, 100, 2,   100,  150, 250, -1.0f, 600, -1.5f, 1.0f, 1800,  1.5f, 1.0f,  8000, -1.5f, 16000, Tube, 4, 30 }, // Trumpets
    { -18, 3.0f, 12, 120, 2,   100,   80, 200,  1.0f, 400, -2.0f, 1.0f, 1200,  2.0f, 1.0f,  7000, -1.0f, 15000, Tube, 5, 35 }, // Trombones
    { -18, 3.0f, 10, 100, 2,   100,  100, 250,  0.0f, 500, -2.0f, 1.0f, 2000,  1.5f, 1.0f,  9000,  1.5f, 17000, Tape, 4, 30 }, // Saxes
    { -18, 2.5f, 10, 100, 2,   100,  200, 300,  0.0f, 800, -1.5f, 1.0f, 3000,  1.0f, 1.0f, 10000,  2.0f, 19000, Tape, 2, 20 }, // Flute
    { -20, 2.0f, 20, 150, 1.5f,100,  120, 250, -1.0f, 400, -2.0f, 0.8f, 3000, -1.0f, 1.2f, 10000,  2.0f, 18000, Tape, 2, 20 }, // Strings
    { -18, 3.0f,  8,  90, 2,   100,  120, 250, -1.0f, 450, -2.0f, 1.0f, 3000,  2.0f, 1.0f, 10000,  1.5f, 18000, Tape, 3, 25 }, // Tres/Cuatro
    { -18, 3.0f,  6,  90, 2,   100,  120, 250, -1.0f, 400, -2.0f, 1.0f, 2800,  2.5f, 1.0f,  9000,  1.5f, 17000, Tube, 3, 25 }, // Requinto
    { -18, 3.0f, 10, 120, 2,   100,  100, 200, -1.0f, 350, -2.5f, 1.0f, 2200,  1.0f, 1.0f,  9000,  1.0f, 16000, Tape, 3, 25 }, // Segunda
    { -18, 3.0f, 10, 100, 2,   100,  120, 250, -1.0f, 500, -2.0f, 1.0f, 2500,  1.5f, 1.0f,  8000,  1.0f, 16000, Tube, 3, 25 }, // Accordion
    { -20, 2.0f, 30, 200, 1,   100,  120, 250, -1.5f, 500, -2.0f, 0.8f, 3000, -1.0f, 1.0f, 10000,  1.0f, 16000, Tape, 2, 20 }, // Keys/Pads
    { -16, 4.0f, 10, 100, 3,    60,   40,  70,  2.0f, 400, -3.0f, 1.0f, 3500,  2.0f, 1.0f, 10000,  2.0f, 20000, Tape, 5, 35 }, // Drum kit
    { -14, 4.0f, 15, 150, 2,   100,   25,  60,  2.0f, 300, -3.0f, 1.0f, 1500,  1.0f, 1.0f,  6000, -2.0f, 12000, Clip, 6, 40 }, // 808
    { -18, 3.0f, 10, 120, 2,   100,  100, 200, -1.0f, 400, -2.0f, 1.0f, 2500,  1.5f, 1.0f,  8000, -1.0f, 15000, Tube, 5, 35 }, // E-Guitar
}};

Preset getPreset (int genre, int instrument)
{
    instrument = juce::jlimit (0, (int) numInstruments - 1, instrument);
    auto p = basePresets[(size_t) instrument];

    if (genre == Bachata)
    {
        switch (instrument)
        {
            case LeadVocal:    p.ratio = 4.0f; p.p2F = 3500; p.p2G = 2.5f; p.hsG = 3.5f; break; // intimate, forward, airy
            case ElectricBass: p.lsF = 100; p.lsG = 2.5f; p.p2F = 900; p.p2G = 2.5f; p.lpf = 9000; p.rel = 100; break; // melodic bass
            case Bongo:        p.hpf = 120; p.p2G = 3.0f; p.p2F = 4500; p.ratio = 3.5f; break;
            case Guira:        p.hpf = 500; p.p1F = 2400; p.p1G = -3.0f; p.p1Q = 2.0f; p.hsG = 0.0f; break; // softer, less fatigue
            case Requinto:     p.p2F = 3000; p.p2G = 3.0f; break;
            case Kick808:      p.lpf = 10000; p.drive = 5; break;
            default: break;
        }
    }
    else if (genre == Merengue)
    {
        switch (instrument)
        {
            case LeadVocal:    p.ratio = 4.0f; p.atk = 3; break;
            case ElectricBass: p.atk = 5; p.rel = 70; p.p2F = 700; p.lsF = 70; break; // short and punchy
            case Guira:        p.hpf = 350; p.p2F = 6000; p.p2G = 2.0f; p.ratio = 3.5f; break; // loud and driving
            case Tambora:      p.atk = 6; p.rel = 70; p.p2F = 3000; p.p2G = 2.5f; break;
            case Saxophones:   p.p2F = 2200; p.p2G = 2.5f; p.atk = 6; p.rel = 80; break; // jaleo riffs
            case Congas:       p.rel = 70; break;
            default: break;
        }
    }
    else // Salsa
    {
        switch (instrument)
        {
            case Trombones:    p.p2G = 2.5f; p.drive = 6; break; // salsa dura bite
            case Piano:        p.p2F = 3000; p.p2G = 2.5f; break; // montuno articulation
            default: break;
        }
    }
    return p;
}

//==============================================================================
struct Entry { int instrument; Placement placement; };

static const std::vector<Entry>& salsaTable()
{
    static const std::vector<Entry> t {
        { LeadVocal,     {  0,    0,  0, "Mono, dead center. Ride the fader so every word sits on top of the horns. Short plate + 1/8 slapback.", true } },
        { BackingVocals, { -3,    0, 60, "Coro stack split L/R about 60% to leave the center for the sonero. Glue the group with 2-3 dB of bus compression.", true } },
        { Piano,         { -6,    0, 50, "The montuno is the engine: stereo but not too wide. Keep the left hand out of the bass range (cut 200-300 Hz).", true } },
        { ElectricBass,  { -4,    0,  0, "Mono and centered. The tumbao must lock with the conga open tones - always check it in mono.", true } },
        { BabyBass,      { -4,    0,  0, "Mono and centered. Keep the woody attack; do not over-boost the lows or the tumbao turns to mud.", true } },
        { Congas,        { -7,  -30, 20, "Slightly left (audience view). Keep open tones and slaps alive; avoid long reverbs.", true } },
        { Bongo,         { -9,   20, 10, "Slightly right to balance the congas. In the mambo the bongocero takes the bell in this same spot.", true } },
        { Campana,       { -10,  15,  0, "Mono point, slightly right. It drives the mambo but cuts through easily - sit it lower than you think.", true } },
        { Timbales,      { -8,   35, 25, "Right side, opposite the congas. Cascara and fills; cymbal and bell can sit a bit wider.", true } },
        { Clave,         { -14,  -10, 0, "Felt more than heard: low level, mono, near the center. Never let it poke out of the groove.", true } },
        { Maracas,       { -14, -45,  0, "Small detail shaker: mono, panned out to free the center. Keep it low.", true } },
        { Guiro,         { -13,  45,  0, "Mono, panned out opposite the maracas. Trim harsh 1-3 kHz if it gets scratchy.", true } },
        { Trumpets,      { -5,  -35, 25, "Bright and in front during the mambos. Section left of center, against the trombones.", true } },
        { Trombones,     { -5,   35, 25, "Salsa dura signature: right of center, warm 200-400 Hz body but stay out of the piano.", true } },
        { Saxophones,    { -7,    0, 40, "Between trumpets and trombones, slightly behind them. A touch of plate reverb.", true } },
        { Flute,         { -8,  -20, 10, "Charanga flute: slightly left, airy top end, moderate room reverb.", true } },
        { Strings,       { -9,    0, 80, "Charanga violins: wide stereo behind the band, gentle compression only.", true } },
        { TresCuatro,    { -7,  -25, 10, "Son/Puerto Rico flavor: slightly left, keep the metallic attack, cut box tone 400-500 Hz.", true } },
        { KeysPads,      { -12,   0, 90, "Pads fill the back: wide and low, high-passed so they never touch the bass.", true } },
        { DrumKit,       { -6,    0, 60, "Timba/romantica: kick and snare center, overheads wide. Leave the low end to the bass tumbao.", true } },
        { ElectricGuitar,{ -10,  40, 10, "Modern salsa color: right side, behind the horns.", true } },
    };
    return t;
}

static const std::vector<Entry>& bachataTable()
{
    static const std::vector<Entry> t {
        { LeadVocal,     {  0,    0,  0, "Mono, center and very upfront: bachata is the voice. Plate reverb + 1/4 delay throws on phrase ends.", true } },
        { BackingVocals, { -4,    0, 70, "Harmonies spread wide (about 70%) and tucked under the lead. De-ess and bus them together.", true } },
        { Requinto,      { -3,   25,  0, "The star after the voice: mono, slightly right. The chorus pedal gives width - answer the vocal between phrases.", true } },
        { Segunda,       { -7,  -35, 30, "Rhythm arpeggios opposite the requinto, behind the vocal. Cut 300-400 Hz to stay clear.", true } },
        { ElectricBass,  { -3,    0,  0, "Bachata bass is melodic and loud: mono center, solid 80-120 Hz with 800 Hz definition.", true } },
        { Bongo,         { -6,  -20, 10, "Derecho groove (martillo): slightly left with crisp slaps and a short room.", true } },
        { Campana,       { -8,  -15,  0, "Mambo section bell, same spot as the bongo (the same player switches). Mono and controlled.", true } },
        { Guira,         { -8,   35,  0, "The constant pulse: mono, right side. Tame 2-4 kHz so it never fatigues the ear.", true } },
        { KeysPads,      { -12,   0, 90, "Modern pads: wide and low in the back, high-passed around 150 Hz.", true } },
        { Strings,       { -9,    0, 80, "Romantic strings: wide stereo behind the guitars, soft compression.", true } },
        { Saxophones,    { -6,  -15, 20, "Romantic sax lines: slightly left, plate reverb, ride it between vocal phrases.", true } },
        { Kick808,       { -5,    0,  0, "Urban bachata: sub kick mono and centered. Sidechain the bass to it if they collide.", true } },
        { ElectricGuitar,{ -10, -40, 20, "Fusion layer: left side, behind the requinto. Watch the 2-4 kHz clash with the vocal.", true } },
        { Piano,         { -8,    0, 50, "Ballad accompaniment: stereo, behind the guitars. Cut low mids to keep the bass clear.", true } },
        { Congas,        { -9,   25, 20, "Optional color: slightly right, low in the mix, opposite the bongo.", true } },
    };
    return t;
}

static const std::vector<Entry>& merengueTable()
{
    static const std::vector<Entry> t {
        { LeadVocal,     {  0,    0,  0, "Mono, center, bright and confident. Short plate; keep it on top of the sax riffs.", true } },
        { BackingVocals, { -3,    0, 60, "Coro answers split L/R about 60%. Punchy compression for the call and response.", true } },
        { Tambora,       { -4,    0, 30, "The heartbeat: centered with a narrow image. Keep both the stick on the rim and the muted head clear.", true } },
        { Guira,         { -6,   30,  0, "Loud and driving in merengue - much more forward than in bachata. Mono, right of center.", true } },
        { Accordion,     { -5,  -30, 20, "Tipico lead: left of center, opposite the guira. Cut 400-500 Hz boxiness.", true } },
        { Saxophones,    { -4,    0, 60, "Jaleo riffs: stereo section around the center, bright and punchy, short reverb.", true } },
        { Trumpets,      { -5,  -35, 25, "Orquesta merengue: left of center, against the trombones.", true } },
        { Trombones,     { -6,   35, 25, "Right of center, warm body under the trumpets.", true } },
        { Piano,         { -7,    0, 50, "Stereo montuno-style figures behind the horns.", true } },
        { ElectricBass,  { -4,    0,  0, "Short and punchy, mono center, locked with the tambora pattern.", true } },
        { Congas,        { -9,  -30, 20, "Support for the tambora: slightly left, low in the mix.", true } },
        { KeysPads,      { -12,   0, 90, "Synth layers wide and low, high-passed. Merengue de calle can push them louder.", true } },
        { DrumKit,       { -7,    0, 60, "Modern merengue: kick/snare center, overheads wide. Keep the kick tuned to the bass.", true } },
        { ElectricGuitar,{ -10,  40, 10, "Color layer on the right, behind the horns.", true } },
        { Kick808,       { -6,    0,  0, "Merengue de calle / urban: sub mono, centered, sidechain the bass.", true } },
    };
    return t;
}

static const std::vector<Entry>& tableFor (int genre)
{
    if (genre == Bachata)  return bachataTable();
    if (genre == Merengue) return merengueTable();
    return salsaTable();
}

const std::vector<int>& instrumentsForGenre (int genre)
{
    static std::array<std::vector<int>, numGenres> lists = []
    {
        std::array<std::vector<int>, numGenres> l;
        for (int g = 0; g < numGenres; ++g)
            for (auto& e : tableFor (g))
                l[(size_t) g].push_back (e.instrument);
        return l;
    }();
    return lists[(size_t) juce::jlimit (0, (int) numGenres - 1, genre)];
}

Placement getPlacement (int genre, int instrument)
{
    for (auto& e : tableFor (genre))
        if (e.instrument == instrument)
            return e.placement;

    // Not a core instrument of this genre: treat it as a color layer.
    return { -12, 0, 30, "Not a core instrument of this genre: treat it as ear candy - lower level, behind the core band, high-passed.", false };
}

juce::String panToString (int pan)
{
    if (pan == 0) return "C";
    return (pan < 0 ? "L" : "R") + juce::String (std::abs (pan));
}

juce::String imageToString (int spread)
{
    if (spread <= 0) return "MONO";
    if (spread >= 80) return "WIDE STEREO " + juce::String (spread) + "%";
    return "STEREO " + juce::String (spread) + "%";
}
}
