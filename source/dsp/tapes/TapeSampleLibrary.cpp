#include "TapeSampleLibrary.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace CrazyDiamondMachine::Tapes
{
    TapeSampleLibrary::TapeSampleLibrary() : juce::Thread ("Tapes sample loader")
    {
        startThread (juce::Thread::Priority::low);
    }

    TapeSampleLibrary::~TapeSampleLibrary()
    {
        signalThreadShouldExit();
        notify();
        stopThread (10000);

        // The audio thread has stopped by the time the engine is destroyed.
        delete current.exchange (nullptr);
        for (auto& r : retired)
            delete r.set;
        retired.clear();
    }

    void TapeSampleLibrary::requestLoad (const juce::File& folder)
    {
        {
            const juce::ScopedLock sl (lock);
            pendingFolder = folder;
            hasPending = true;
        }
        status = (int) Status::Loading;
        notify();
    }

    juce::String TapeSampleLibrary::getLoadedFolder() const
    {
        const juce::ScopedLock sl (lock);
        return loadedFolder;
    }

    juce::String TapeSampleLibrary::getLastError() const
    {
        const juce::ScopedLock sl (lock);
        return lastError;
    }

    void TapeSampleLibrary::run()
    {
        while (! threadShouldExit())
        {
            wait (250);
            collectGarbage();

            juce::File folder;
            {
                const juce::ScopedLock sl (lock);
                if (! hasPending)
                    continue;
                folder = pendingFolder;
                hasPending = false;
            }

            if (folder == juce::File())
            {
                publish (nullptr);
                const juce::ScopedLock sl (lock);
                loadedFolder = {};
                lastError = {};
                status = (int) Status::Empty;
                continue;
            }

            juce::String error;
            auto set = loadFolder (folder, error);

            if (threadShouldExit())
                break;

            if (set != nullptr)
            {
                const int count = (int) set->samples.size();
                publish (std::move (set));
                const juce::ScopedLock sl (lock);
                loadedFolder = folder.getFullPathName();
                lastError = {};
                numLoaded = count;
                status = (int) Status::Ready;
            }
            else
            {
                const juce::ScopedLock sl (lock);
                lastError = error;
                status = (int) Status::Failed;
            }
        }
    }

    void TapeSampleLibrary::publish (std::unique_ptr<SampleSet> newSet)
    {
        auto* old = current.exchange (newSet.release());
        if (old != nullptr)
            retired.push_back ({ old, blocksDone.load() });
        if (current.load() == nullptr)
            numLoaded = 0;
    }

    void TapeSampleLibrary::collectGarbage()
    {
        const auto done = blocksDone.load();

        for (auto it = retired.begin(); it != retired.end();)
        {
            // A block that finished after the swap proves the old set is no longer read.
            if (done > it->blocksAtRetire)
            {
                delete it->set;
                it = retired.erase (it);
            }
            else
            {
                ++it;
            }
        }
    }

    //==============================================================================
    int TapeSampleLibrary::parseNoteFromFilename (const juce::String& stem)
    {
        const auto upper = stem.toUpperCase();

        // 1. A note name: letter A-G, optional #/b, optional '-', octave digit(s). Last match wins.
        int found = -1;
        for (int i = 0; i < upper.length(); ++i)
        {
            const auto c = upper[i];
            if (c < 'A' || c > 'G')
                continue;

            // The letter must not be part of a longer word ("VIOLINS" contains no valid match
            // because the following character must be an accidental, '-' or a digit).
            if (i > 0 && juce::CharacterFunctions::isLetter (upper[i - 1]))
                continue;

            int j = i + 1;
            int accidental = 0;
            if (j < stem.length() && stem[j] == '#') { accidental = 1; ++j; }
            else if (j < stem.length() && stem[j] == 'b') { accidental = -1; ++j; }

            bool negative = false;
            if (j < upper.length() && upper[j] == '-') { negative = true; ++j; }

            if (j >= upper.length() || ! juce::CharacterFunctions::isDigit (upper[j]))
                continue;

            int octave = 0;
            while (j < upper.length() && juce::CharacterFunctions::isDigit (upper[j]))
                octave = octave * 10 + (int) (upper[j++] - '0');
            if (negative)
                octave = -octave;

            // Must not continue into more letters/digits ("C4X" is not a note).
            if (j < upper.length() && juce::CharacterFunctions::isLetter (upper[j]))
                continue;

            static const int semitone[] = { 9, 11, 0, 2, 4, 5, 7 }; // A B C D E F G
            const int note = (octave + 1) * 12 + semitone[(int) (c - 'A')] + accidental;
            if (note >= 0 && note <= 127)
                found = note;
        }

        if (found >= 0)
            return found;

        // 2. Otherwise the last number in the name, if it's a valid MIDI note.
        int last = -1;
        for (int i = 0; i < upper.length();)
        {
            if (! juce::CharacterFunctions::isDigit (upper[i])) { ++i; continue; }
            int value = 0;
            while (i < upper.length() && juce::CharacterFunctions::isDigit (upper[i]))
                value = std::min (100000, value * 10 + (int) (upper[i++] - '0'));
            last = value;
        }

        return (last >= 0 && last <= 127) ? last : -1;
    }

    std::unique_ptr<SampleSet> TapeSampleLibrary::loadFolder (const juce::File& folder, juce::String& error)
    {
        if (! folder.isDirectory())
        {
            error = "Folder not found";
            return nullptr;
        }

        juce::AudioFormatManager formats;
        formats.registerBasicFormats();

        auto set = std::make_unique<SampleSet>();
        set->folder = folder.getFullPathName();

        auto files = folder.findChildFiles (juce::File::findFiles, false, "*.wav;*.WAV");
        files.sort();

        bool used[128] {};

        for (const auto& file : files)
        {
            if ((int) set->samples.size() >= maxFiles)
                break;

            const int note = parseNoteFromFilename (file.getFileNameWithoutExtension());
            if (note < 0 || used[note])
                continue;

            std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
            if (reader == nullptr || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 4)
                continue;

            const auto length = (int) std::min<juce::int64> (reader->lengthInSamples,
                                                             (juce::int64) (maxSecondsPerFile * reader->sampleRate));
            const int channels = (int) juce::jlimit (1u, 2u, reader->numChannels);

            juce::AudioBuffer<float> raw (channels, length);
            if (! reader->read (&raw, 0, length, 0, true, channels > 1))
                continue;

            SampleSet::Sample sample;
            sample.sampleRate = reader->sampleRate;
            sample.rootNote = note;
            sample.audio.setSize (1, length);
            sample.audio.copyFrom (0, 0, raw, 0, 0, length);
            if (channels > 1)
            {
                sample.audio.addFrom (0, 0, raw, 1, 0, length);
                sample.audio.applyGain (0.5f);
            }

            used[note] = true;
            set->samples.push_back (std::move (sample));
        }

        if (set->samples.empty())
        {
            error = "No WAV files with a recognisable key in their name";
            return nullptr;
        }

        set->buildKeyMap();
        return set;
    }
}
