// tmbr_render: renders a generated test signal through the core engine and
// writes input and output as 32-bit float WAV files. Used for analysis
// (spectrograms, metrics) – no audio files are needed.
//
// Usage:
//   tmbr_render <signal> <out-prefix> [key=value ...]
//   signal: voice | voice-vib | voice-steady | vowelswitch | drums | noise | sweep | sine | impulse | silence | formant500 | bump500
//   keys:   engine=a|c (default a)
//           concept A: rotate span fold drift detail low   (te envms glift: analysis tuning)
//           concept C: mass tension damp drive depth tilt
//           both:      mix tap(0..5) limiter(0/1) sr seconds
// Writes <out-prefix>_in.wav and <out-prefix>_out.wav.

#include "../tests/TestSignals.h"
#include "tmbr/Engine.h"
#include "tmbr/MembraneEngine.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{
void writeWav (const std::string& path, const std::vector<float>& x, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f)
    {
        std::fprintf (stderr, "cannot write %s\n", path.c_str());
        std::exit (1);
    }
    auto u32 = [&] (std::uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [&] (std::uint16_t v) { std::fwrite (&v, 2, 1, f); };
    const auto dataBytes = static_cast<std::uint32_t> (x.size() * 4);
    std::fwrite ("RIFF", 1, 4, f);
    u32 (36 + dataBytes);
    std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16);
    u16 (3); // IEEE float
    u16 (1); // mono
    u32 (static_cast<std::uint32_t> (sr));
    u32 (static_cast<std::uint32_t> (sr * 4));
    u16 (4);
    u16 (32);
    std::fwrite ("data", 1, 4, f);
    u32 (dataBytes);
    std::fwrite (x.data(), 4, x.size(), f);
    std::fclose (f);
}
} // namespace

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage: tmbr_render <signal> <out-prefix> [key=value ...]\n");
        return 1;
    }
    const std::string signal = argv[1], prefix = argv[2];
    tmbr::core::Params p;
    tmbr::core::MembraneParams c;
    bool conceptC = false;
    float sr = 48000.0f, seconds = 4.0f;
    int teIter = -1;
    float envMs = -1.0f;
    float gl = -1.0f;
    for (int i = 3; i < argc; ++i)
    {
        const char* eq = std::strchr (argv[i], '=');
        if (! eq)
            continue;
        const std::string key (argv[i], static_cast<size_t> (eq - argv[i]));
        const float v = std::strtof (eq + 1, nullptr);
        if (key == "engine") conceptC = (eq[1] == 'c' || eq[1] == 'C');
        else if (key == "mass") c.mass = v;
        else if (key == "tension") c.tension = v;
        else if (key == "damp") c.damp = v;
        else if (key == "drive") c.drive = v;
        else if (key == "depth") c.depth = v;
        else if (key == "tilt") c.tilt = v;
        else if (key == "rotate") p.rotate = v;
        else if (key == "span") p.span = v;
        else if (key == "fold") p.fold = v;
        else if (key == "drift") p.drift = v;
        else if (key == "detail") p.detail = v;
        else if (key == "low") p.low = v;
        else if (key == "mix") p.mix = c.mix = v;
        else if (key == "tap") p.tap = c.tap = static_cast<tmbr::core::Tap> (static_cast<int> (v));
        else if (key == "limiter") p.limiter = c.limiter = v != 0.0f;
        else if (key == "sr") sr = v;
        else if (key == "seconds") seconds = v;
        else if (key == "te") teIter = static_cast<int> (v);
        else if (key == "envms") envMs = v;
        else if (key == "glift") gl = v; // ratio of DETAIL
        else std::fprintf (stderr, "unknown key %s\n", key.c_str());
    }

    namespace ts = tmbr::test;
    const int n = static_cast<int> (seconds * sr);
    ts::Signal in;
    if (signal == "voice") in = ts::voice (n, sr);
    else if (signal == "voice-vib") { ts::VoiceOptions o; o.consonants = false; in = ts::voice (n, sr, o); }
    else if (signal == "voice-steady") { ts::VoiceOptions o; o.vibratoHz = 0; o.consonants = false; in = ts::voice (n, sr, o); }
    else if (signal == "drums") in = ts::drums (n, sr);
    else if (signal == "noise") in = ts::whiteNoise (n, 0.2f);
    else if (signal == "sweep") in = ts::sweep (n, 20.0f, 20000.0f, sr, 0.3f);
    else if (signal == "sine") in = ts::sine (n, 220.0f, sr, 0.3f);
    else if (signal == "impulse") in = ts::impulse (n, n / 4);
    else if (signal == "silence") in = ts::silence (n);
    else if (signal == "formant500") in = ts::resonate (ts::whiteNoise (n, 0.3f), 500.0f, 300.0f, sr);
    else if (signal == "bump500") in = ts::shapedNoise (n, 500.0f, 0.5f, 20.0f, sr);
    else if (signal == "vowelswitch")
    {
        // Formant jumps 500 Hz -> 2.5 kHz -> 500 Hz ... every second: shows
        // inertia, overshoot and ringing of concept C.
        in.clear();
        for (int k = 0; static_cast<int> (in.size()) < n; ++k)
        {
            const auto part = ts::shapedNoise (static_cast<int> (sr), k % 2 ? 2500.0f : 500.0f, 0.4f, 20.0f, sr, 0.05f);
            in.insert (in.end(), part.begin(), part.end());
        }
        in.resize (static_cast<size_t> (n));
    }
    else
    {
        std::fprintf (stderr, "unknown signal %s\n", signal.c_str());
        return 1;
    }

    tmbr::core::Engine a;
    tmbr::core::MembraneEngine m;
    tmbr::core::SpectralEngine* e = &a;
    if (conceptC)
    {
        m.setParams (c);
        e = &m;
    }
    else
    {
        a.setParams (p);
        if (teIter >= 0 || envMs >= 0.0f)
            a.setAnalysisOptions (teIter < 0 ? 0 : teIter, envMs < 0.0f ? 0.0f : envMs);
        if (gl >= 0.0f)
            a.setGainLifterRatio (gl);
    }
    if (! e->prepare (sr, 512))
        return 1;
    ts::Signal out (in.size());
    for (size_t pos = 0; pos < in.size(); pos += 512)
    {
        const int len = static_cast<int> (in.size() - pos < 512 ? in.size() - pos : 512);
        e->process (in.data() + pos, out.data() + pos, len);
    }
    writeWav (prefix + "_in.wav", in, static_cast<int> (sr));
    writeWav (prefix + "_out.wav", out, static_cast<int> (sr));
    std::printf ("latency %d samples, fft %d, hop %d\n", e->latencySamples(), e->fftSize(), e->hopSize());
    return 0;
}
