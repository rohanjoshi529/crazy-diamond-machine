#pragma once

#include <juce_core/juce_core.h>
#include "SampleSet.h"
#include <atomic>
#include <memory>
#include <vector>

namespace CrazyDiamondMachine::Tapes
{
    /**
        Loads a folder of WAV files (one per key) on a background thread and hands the
        result to the audio thread without locks:

        - The loader builds a complete SampleSet, then publishes it with an atomic swap.
        - The audio thread calls acquireForBlock() at the start of each block and
          releaseBlock() at the end, and uses only that pointer in between.
        - A replaced set is deleted (on the loader thread) only after the audio thread
          has finished a block that started after the swap, so it can't still be in use.

        File names give the key: a note name such as "C4", "F#2" or "Db5" (C4 = MIDI 60),
        or otherwise the last number 0-127 in the name ("Violins_060.wav").
    */
    class TapeSampleLibrary final : private juce::Thread
    {
    public:
        enum class Status { Empty = 0, Loading = 1, Ready = 2, Failed = 3 };

        static constexpr int maxFiles = 128;
        static constexpr double maxSecondsPerFile = 12.0;

        TapeSampleLibrary();
        ~TapeSampleLibrary() override;

        /** Starts loading a folder (an invalid File unloads). Call from any non-audio thread. */
        void requestLoad (const juce::File& folder);

        // Audio thread (real-time safe)
        const SampleSet* acquireForBlock() noexcept { return current.load(); }
        void releaseBlock() noexcept { blocksDone.fetch_add (1); }

        // Any thread
        Status getStatus() const noexcept { return (Status) status.load(); }
        int getNumLoaded() const noexcept { return numLoaded.load(); }
        juce::String getLoadedFolder() const;
        juce::String getLastError() const;

        /** Blocking load (used by the thread, and by tests). Returns nullptr on failure. */
        static std::unique_ptr<SampleSet> loadFolder (const juce::File& folder, juce::String& error);

        /** MIDI note from a file name without extension, or -1. */
        static int parseNoteFromFilename (const juce::String& stem);

    private:
        void run() override;
        void publish (std::unique_ptr<SampleSet> newSet);
        void collectGarbage();

        std::atomic<SampleSet*> current { nullptr };
        std::atomic<std::uint64_t> blocksDone { 0 };

        struct Retired
        {
            SampleSet* set;
            std::uint64_t blocksAtRetire;
        };
        std::vector<Retired> retired; // loader thread / destructor only

        juce::CriticalSection lock;   // guards the fields below (never taken on the audio thread)
        juce::File pendingFolder;
        bool hasPending = false;
        juce::String loadedFolder, lastError;

        std::atomic<int> status { (int) Status::Empty };
        std::atomic<int> numLoaded { 0 };
    };
}
