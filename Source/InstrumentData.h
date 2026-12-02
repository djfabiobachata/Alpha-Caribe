#pragma once

#include <juce_core/juce_core.h>
#include <vector>

// Genre / instrument knowledge base: recommended processing and mix placement.
namespace Caribe
{
    enum Genre { Salsa = 0, Bachata, Merengue, numGenres };

    enum Instrument
    {
        LeadVocal = 0, BackingVocals, Piano, ElectricBass, BabyBass,
        Congas, Bongo, Campana, Timbales, Clave, Maracas, Guiro, Guira, Tambora,
        Trumpets, Trombones, Saxophones, Flute, Strings, TresCuatro,
        Requinto, Segunda, Accordion, KeysPads, DrumKit, Kick808, ElectricGuitar,
        numInstruments
    };

    enum SatType { Tape = 0, Tube, Clip };

    struct Preset
    {
        // compressor
        float thr, ratio, atk, rel, makeup, mix;
        // eq
        float hpf, lsF, lsG, p1F, p1G, p1Q, p2F, p2G, p2Q, hsF, hsG, lpf;
        // saturation
        int satType; float drive, satMix;
    };

    struct Placement
    {
        float levelDb;   // fader level relative to the lead vocal (0 dB)
        int   pan;       // -100 (L) .. +100 (R)
        int   spread;    // 0 = mono point, 100 = full stereo width
        const char* tip;
        bool  core;      // true if the instrument is a core part of the genre
    };

    juce::StringArray genreNames();
    juce::StringArray instrumentNames();            // full names, parameter order
    juce::String      shortName (int instrument);   // 3-5 letter tag used on the stage map

    const std::vector<int>& instrumentsForGenre (int genre);   // core instruments, display order
    Preset    getPreset (int genre, int instrument);
    Placement getPlacement (int genre, int instrument);

    juce::String panToString (int pan);
    juce::String imageToString (int spread);
}
