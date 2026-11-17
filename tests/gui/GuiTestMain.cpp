#include <catch2/catch_session.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

#if JUCE_LINUX
#include <X11/Xlib.h>
#endif

namespace
{
#if JUCE_LINUX
// JUCE only looks up the window manager atoms, so under xvfb-run, where no window manager has created them, a window
// on the desktop reads property 0 and X aborts the run. Creating them first, as a window manager would, avoids that.
// The connection stays open for the whole run: Xvfb resets, and forgets the atoms, when its last client disconnects.
class WindowManagerAtoms
{
public:
    WindowManagerAtoms() : display_(XOpenDisplay(nullptr))
    {
        if (display_ == nullptr)
        {
            return;
        }
        // The atoms juce::XWindowSystemUtilities::Atoms looks up without creating them.
        for (const auto* name : {"WM_PROTOCOLS", "WM_TAKE_FOCUS", "WM_DELETE_WINDOW", "_NET_WM_PING", "WM_CHANGE_STATE",
                                 "WM_STATE", "_NET_WM_WINDOW_TYPE", "_NET_WM_STATE", "_NET_WM_STATE_HIDDEN",
                                 "_NET_WM_STATE_MAXIMIZED_HORZ", "_NET_WM_STATE_MAXIMIZED_VERT"})
        {
            XInternAtom(display_, name, False);
        }
        XSync(display_, False);
    }

    WindowManagerAtoms(const WindowManagerAtoms&) = delete;
    WindowManagerAtoms& operator=(const WindowManagerAtoms&) = delete;
    WindowManagerAtoms(WindowManagerAtoms&&) = delete;
    WindowManagerAtoms& operator=(WindowManagerAtoms&&) = delete;

    ~WindowManagerAtoms()
    {
        if (display_ != nullptr)
        {
            XCloseDisplay(display_);
        }
    }

private:
    Display* display_;
};
#endif
} // namespace

// Components need the JUCE message manager and desktop, so the GUI tests bring their own main.
int main(int argc, char* argv[])
{
#if JUCE_LINUX
    const WindowManagerAtoms atoms;
#endif
    const juce::ScopedJuceInitialiser_GUI juce;
    return Catch::Session().run(argc, argv);
}
