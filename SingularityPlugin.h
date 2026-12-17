#pragma once
#include <span>
#include "SingularityParameter.h"
#include <cstdint>
#include <optional>

using ActionValue = std::variant< std::monostate, bool, std::int64_t, double, std::string>;
using ActionResult = std::optional<std::pair<std::string, ActionValue>>;

template<typename SampleType>
using AudioInputBuffer = std::span<const SampleType* const>;

template<typename SampleType>
using AudioOutputBuffer = std::span<SampleType* const>;

enum class AudioLayout
{
    mono,
    stereo
};

struct AudioBus
{
    std::string name;
    AudioLayout layout;
    bool activeByDefault = true;
};

struct AudioConfiguration
{
    std::vector<AudioBus> inputs;
    std::vector<AudioBus> outputs;
};

template<typename P>
concept SingularityFxPlugin =
    requires(P& plugin,
        AudioInputBuffer<float> fin, AudioOutputBuffer<float> fout,
        AudioInputBuffer<double> din, AudioOutputBuffer<double> dout,
        int n, 
        std::span<const MidiEvent> events,
        ParameterValues params,
        double sampleRate, 
        int maxBlockSize,
        std::string_view name, 
        const ActionValue& value)
    {
        plugin.template process<float>  (fin,  fout, n, events, params);
        plugin.template process<double> (din,  dout, n, events, params);
        plugin.prepare(sampleRate, maxBlockSize);
        plugin.handleAction(name, value);
        { P::getParameters() };
        { P::getAudioConfiguration() };
        { P::getEditorUri() };
        requires !P::isInstrument;
    };

template<typename P>
concept SingularityInstrumentPlugin =
    requires(P& plugin,
        AudioOutputBuffer<float>  fout,
        AudioOutputBuffer<double> dout,
        int n, 
        std::span<const MidiEvent> events,
        ParameterValues params,
        double sampleRate, 
        int maxBlockSize,
        std::string_view name, 
        const ActionValue& value)
    {
        plugin.template process<float>  (fout, n, events, params);
        plugin.template process<double> (dout, n, events, params);
        plugin.prepare(sampleRate, maxBlockSize);
        plugin.handleAction(name, value);
        { P::getParameters() };
        { P::getAudioConfiguration() };
        requires P::isInstrument;
    };

/**
 * Optional plugin callback: void reset()
 *
 * Clears DSP history while preserving settings and allocated resources.
 * May run on the audio thread; avoid allocations and blocking.
 */
template<typename P>
concept HasReset = requires(P& plugin)
{
    { plugin.reset() } -> std::same_as<void>;
};

std::vector<std::byte> getResource(std::string_view name);

class PluginContext
{
public:
    // Should be called on the main/UI thread only!
    virtual void setLatency(int latencyInSamples) = 0;
    virtual void setTailSizeSamples(int tailSizeInSamples) = 0;

    virtual void sendToUI(AudioInputBuffer<float> data, int numSamples) = 0;
    virtual void sendToUI(AudioInputBuffer<double> data, int numSamples) = 0;
};

template<typename P>
concept SingularityPlugin = SingularityFxPlugin<P> || SingularityInstrumentPlugin<P>;
