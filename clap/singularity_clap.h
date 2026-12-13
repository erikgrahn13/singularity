#pragma once

#include <atomic>

#include "clap/helpers/plugin.hxx"

#include "SingularityPlugin.h"
#include "SingularityEditor2.h"


template<SingularityPlugin PluginType>
class Clap final : public  clap::helpers::Plugin<clap::helpers::MisbehaviourHandler::Terminate, clap::helpers::CheckingLevel::Maximal> ,
                   public PluginContext,
                   public SingularityEditor
{
public:
    Clap(const clap_plugin_descriptor_t *desc, const clap_host &host)
        : Plugin(desc, &host)
    {}
    void setLatency(int latencyInSamples) override {};
    void setTailSizeSamples(int tailSizeInSamples) override {};
    void sendToUI(AudioInputBuffer<float> data, int numsamples) override {} 
    void sendToUI(AudioInputBuffer<double> data, int numsamples) override {} 


protected:
    PluginType plugin_{*this};

private:
    // singularity helper functions
    void handInputEvents(const clap_input_events *in)
    {
        for(int i = 0; i < in->size(in); ++i)
        {
            auto event = in->get(in, i);

            if(event->space_id != CLAP_CORE_EVENT_SPACE_ID)
                continue;

            switch(event->type)
            {
                case CLAP_EVENT_PARAM_VALUE:
                auto param = reinterpret_cast<const clap_event_param_value_t*>(event);

                if(param->param_id == CLAP_INVALID_ID - 1)
                {
                    bypassValue_.store(param->value);
                    break;
                }
                
                for(std::size_t j = 0; j < parameterDefinitions_.size(); ++j)
                {
                    if(parameterDefinitions_[j].id == param->param_id)
                    {
                        parameterValues_[j].store(param->value);
                        break;
                    }
                }
            }
        }
    }

    void handleOutputEvents(const clap_output_events_t *out)
    {
        // TODO: implement this function
    }

    // clap_plugin
    bool init() noexcept override
    {
        for(std::size_t i = 0; i < parameterDefinitions_.size(); ++i)
        {
            std::visit([&](const auto& definition)
            {
                using Type = std::remove_cvref_t<decltype(definition)>;
    
                if constexpr (std::is_same_v<Type, ContinuousParameter>)
                {
                    parameterValues_[i].store(definition.defaultValue);
                }
                else if constexpr (std::is_same_v<Type, SteppedParameter>)
                {
                    parameterValues_[i].store(definition.defaultValue);
                }
                else if constexpr (std::is_same_v<Type, BooleanParameter>)
                {
                    parameterValues_[i].store(definition.defaultValue);
                }
                else if constexpr (std::is_same_v<Type, ChoiceParameter>)
                {
                    parameterValues_[i].store(definition.defaultIndex);
                }
    
            }, parameterDefinitions_[i].definition);
        }
        return true;
    }

    clap_process_status process(const clap_process *process) noexcept override
    {
        handInputEvents(process->in_events);

        auto inputSpan = std::span<const float* const>(process->audio_inputs->data32, process->audio_inputs->channel_count);
        auto outputSpan = std::span<float* const>(process->audio_outputs->data32, process->audio_outputs->channel_count);

        MidiEvents midiEvent{};

        
        for(int i = 0; i < parameterValues_.size(); ++i)
        {
            const double value = parameterValues_[i].load();

            for(int j = 0; j < process->frames_count; ++j)
            {
                parameterBuffers_[i][j] = value;
            }
        }

        ParameterValues parameterValues {parameterDefinitions_, parameterBuffers_, {}};
        plugin_.template process<float>(inputSpan, outputSpan, process->frames_count, midiEvent, parameterValues);

        return CLAP_PROCESS_CONTINUE;
    }

    bool activate(double sampleRate, uint32_t minFrameCount, uint32_t maxFrameCount) noexcept override
    {
        for(auto& parameterBuffer :parameterBuffers_)
        {
            parameterBuffer.resize(maxFrameCount);
        }

        plugin_.prepare(sampleRate, maxFrameCount);
        return true;
    }

    void reset() noexcept override
    {

    }

    // clap_plugin_audio_ports
    bool implementsAudioPorts() const noexcept override
    {
        return true;
    }

    uint32_t audioPortsCount(bool isInput) const noexcept override
    {
        return 1;
    }

    bool audioPortsInfo(uint32_t index, bool isInput, clap_audio_port_info *info) const noexcept override
    {
        info->id = index;
        snprintf(info->name, sizeof(info->name), "%s", "My Port Name");
        info->channel_count = 2;
        info->flags = CLAP_AUDIO_PORT_IS_MAIN;
        info->port_type = CLAP_PORT_STEREO;
        info->in_place_pair = CLAP_INVALID_ID;

        return true;
    }

    // clap_plugin_params
    bool implementsParams() const noexcept override
    {
        return true;
    }

    uint32_t paramsCount() const noexcept override
    {
        return parameterDefinitions_.size() + 1; // + 1 for default bypass parameter
    }

    bool paramsInfo(uint32_t paramIndex, clap_param_info *info) const noexcept override
    {
        if(paramIndex == 0)
        {
            info->id = CLAP_INVALID_ID - 1;
            info->flags = CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_BYPASS | CLAP_PARAM_IS_STEPPED;
            info->min_value = 0;
            info->max_value = 1;
            info->default_value = 0;
            strcpy(info->name, "Bypass");

            return true;
        }

        const auto& parameter = parameterDefinitions_[paramIndex-1]; // -1 here since paramIndex 0 is bypass
        info->id = parameter.id;
        strcpy(info->name, parameter.name.c_str());
        strcpy(info->module, parameter.group.c_str());
        
        const auto flags = parameter.direction == ParameterDirection::output ? CLAP_PARAM_IS_READONLY : CLAP_PARAM_IS_AUTOMATABLE;

        std::visit([&](const auto& definition)
        {
            using Type = std::remove_cvref_t<decltype(definition)>;

            if constexpr (std::is_same_v<Type, ContinuousParameter>)
            {
                info->flags = flags;
                info->min_value = definition.minValue;
                info->max_value = definition.maxValue;
                info->default_value = definition.defaultValue;
            }
            else if constexpr (std::is_same_v<Type, SteppedParameter>)
            {
                info->flags = flags | CLAP_PARAM_IS_STEPPED;
                info->min_value = definition.minValue;
                info->max_value = definition.maxValue;
                info->default_value = definition.defaultValue;
            }
            else if constexpr (std::is_same_v<Type, BooleanParameter>)
            {
                info->flags = flags | CLAP_PARAM_IS_STEPPED;
                info->min_value = 0;
                info->max_value = 1;
                info->default_value = definition.defaultValue;
            }
            else if constexpr (std::is_same_v<Type, ChoiceParameter>)
            {
                info->flags = flags | CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_ENUM;
                info->min_value = 0;
                info->max_value = definition.choices.size() - 1;
                info->default_value = definition.defaultIndex;
            }

        }, parameter.definition);

        return true;
    }

    bool paramsValue(clap_id paramId, double *value) noexcept override
    {
        if(paramId == CLAP_INVALID_ID - 1)
        {
            *value = bypassValue_.load();
            return true;
        }

        for(std::size_t i = 0; i < parameterDefinitions_.size(); ++i)
        {
            if(parameterDefinitions_[i].id == paramId)
            {
                *value = parameterValues_[i].load();
                return true;
            }
        }
        return false;
    }

    void paramsFlush(const clap_input_events *in, const clap_output_events *out) noexcept override
    {
        if(in)
            handInputEvents(in);
        if(out)
            handleOutputEvents(out);
    }

    // clap_plugin_gui
    bool implementsGui() const noexcept override
    {
        return true;
    }

    bool guiIsApiSupported(const char *api, bool isFloating) noexcept override
    {
        if(!isFloating && !strcmp(api, CLAP_WINDOW_API_X11))
            return true;
        else if(!isFloating && !strcmp(api, CLAP_WINDOW_API_COCOA))
            return true;
        else if(!isFloating && !strcmp(api, CLAP_WINDOW_API_WIN32))
            return true;
        else
            return false;
    }

    bool guiCreate(const char *api, bool isFloating) noexcept override
    {
        return true;
    }

    using ParameterDefinitions = std::remove_cvref_t<decltype(PluginType::getParameters())>;
    ParameterDefinitions parameterDefinitions_ = PluginType::getParameters();

    std::array<std::atomic<double>, std::tuple_size_v<ParameterDefinitions>> parameterValues_{};
    std::array<std::vector<double>, std::tuple_size_v<ParameterDefinitions>> parameterBuffers_;

    std::atomic<double> bypassValue_{0.0};
};

