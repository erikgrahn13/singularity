#include "SingularityVST3Editor.h"
#include PLUGIN_CLASS_HEADER
#include "controller.h"

#include "pluginterfaces/base/funknownimpl.h"

#if defined(__linux__)
#include <glib.h>
#endif

SingularityVST3Editor::SingularityVST3Editor(
    Steinberg::Vst::EditController* controller)
    : Steinberg::Vst::EditorView(controller),
      SingularityEditor(
        PLUGIN_CLASS::getParameters(),
#if defined(__linux__)
          "xcb"
#else
          nullptr
#endif
      )
{
    setRect({0, 0, 800, 800});
}

// double SingularityVST3Editor::getParameter(std::string_view name)
// {
//     return controller->normalizedParamToPlain(id, controller->getParamNormalized(id));
// }

// void SingularityVST3Editor::setParameter(std::string_view name, double value)
// {
//     const double normalized = controller->plainParamToNormalized(id, value);
    
//     controller->beginEdit(id);
//     controller->setParamNormalized(id, normalized);
//     controller->performEdit(id, normalized);
//     controller->endEdit(id);
// }

double SingularityVST3Editor::getParameterById(unsigned int id)
{
    return controller->normalizedParamToPlain(
        id, controller->getParamNormalized(id));
}

void SingularityVST3Editor::setParameterById(
    unsigned int id, double value)
{
    const double normalized =
        controller->plainParamToNormalized(id, value);

    controller->beginEdit(id);
    controller->setParamNormalized(id, normalized);
    controller->performEdit(id, normalized);
    controller->endEdit(id);
}

bool SingularityVST3Editor::popUiAudioBlock(UiAudioBlock &block)
{
    return static_cast<VST3Controller*>(getController())->popUiAudioBlock(block);
}

Steinberg::tresult PLUGIN_API SingularityVST3Editor::findParameter(Steinberg::int32 xPos, Steinberg::int32 yPos, Steinberg::Vst::ParamID &resultTag)
{
    if (const auto id = hitTestHelper(xPos, yPos))
    {
        resultTag = *id;
        return Steinberg::kResultTrue;
    }
    return Steinberg::kResultFalse;
}

void SingularityVST3Editor::attachedToParent()
{
    attachView(systemWindow);
    Steinberg::Vst::EditorView::attachedToParent();
}

void SingularityVST3Editor::removedFromParent()
{
#if defined(__linux__)
    if(auto runLoop = Steinberg::U::cast<Steinberg::Linux::IRunLoop>(plugFrame))
    {
        runLoop->unregisterEventHandler(this);
        runLoop->unregisterTimer(this);
    }
#endif
    Steinberg::Vst::EditorView::removedFromParent();
}

Steinberg::tresult PLUGIN_API SingularityVST3Editor::setContentScaleFactor(Steinberg::IPlugViewContentScaleSupport::ScaleFactor factor)
{
    return Steinberg::kResultOk;
}

Steinberg::tresult PLUGIN_API SingularityVST3Editor::isPlatformTypeSupported(Steinberg::FIDString type)
{
    #if SMTG_OS_WINDOWS
        if(strcmp(type, Steinberg::kPlatformTypeHWND) == 0)
            return Steinberg::kResultTrue;
    #elif SMTG_OS_MACOS
        if(strcmp(type, Steinberg::kPlatformTypeNSView) == 0)
            return Steinberg::kResultTrue;
    #elif SMTG_OS_LINUX
        if(strcmp(type, Steinberg::kPlatformTypeX11EmbedWindowID) == 0)
            return Steinberg::kResultTrue;
        if(strcmp(type, Steinberg::kPlatformTypeWaylandSurfaceID) == 0)
            return Steinberg::kResultTrue;
    #endif

    return Steinberg::kInvalidArgument;
}

Steinberg::tresult PLUGIN_API SingularityVST3Editor::canResize() 
{ 
    return PLUGIN_CLASS::isResizable ? Steinberg::kResultTrue : Steinberg::kResultFalse; 
}

Steinberg::tresult PLUGIN_API SingularityVST3Editor::checkSizeConstraint(Steinberg::ViewRect* rectToCheck)
{
    // TODO: investigate this function a little more and what constraints should exist
    return Steinberg::kResultTrue;
}

Steinberg::tresult PLUGIN_API SingularityVST3Editor::onSize(Steinberg::ViewRect* newSize)
{
    // getView().resize(newSize->right - newSize->left, newSize->bottom - newSize->top);
    return EditorView::onSize (newSize);
}

void SingularityVST3Editor::requestResize(int width, int height)
{
    Steinberg::ViewRect requested{0, 0, width, height};
    plugFrame->resizeView(this, &requested);
}

void SingularityVST3Editor::dispatchAction(std::string_view name, const ActionValue& value)
{
    auto* vst3Controller = static_cast<VST3Controller*>(getController());
    vst3Controller->sendAction(name, value);
}


#if defined(__linux__)
Steinberg::tresult PLUGIN_API SingularityVST3Editor::setFrame(Steinberg::IPlugFrame* frame)
{
    const auto result = Steinberg::Vst::EditorView::setFrame(frame);
    if (auto runLoop = Steinberg::U::cast<Steinberg::Linux::IRunLoop>(plugFrame))
    {
        const int fd = getViewFileDescriptor();
        runLoop->registerEventHandler(this, fd);
        runLoop->registerTimer(this, 4);
    }

    return result;
}

void PLUGIN_API SingularityVST3Editor::onFDIsSet(Steinberg::Linux::FileDescriptor)
{
    onTimer();
}

void PLUGIN_API SingularityVST3Editor::onTimer()
{
    // Process pending GTK/WebKit events without blocking the host's GUI thread.
    for (int i = 0; i < 32 && g_main_context_iteration(nullptr, FALSE); ++i)
    {
    }
}

#endif
