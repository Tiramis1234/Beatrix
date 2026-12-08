#include <beatrix/gui/Logo.h>

namespace BeatrixBinaryData
{
// Defined by the beatrix_binary_data target, which embeds the files listed in src/app/CMakeLists.txt. Declared here
// rather than through the generated BinaryData.h, which clang-tidy does not see without a build.
const char* getNamedResource(const char* resourceNameUTF8, int& dataSizeInBytes);
} // namespace BeatrixBinaryData

namespace beatrix
{
namespace
{
// juceaide turns the file name "LogoMark.png" into the resource name "LogoMark_png".
constexpr const char* logoMarkResource = "LogoMark_png";
} // namespace

juce::Image logoImage()
{
    // getNamedResource sets the size on every path, found or not. Any initial value is overwritten, so Mull's change of
    // it (cxx_init_const) is a mutant no test can kill; the variable is left uninitialised on purpose.
    int size; // NOLINT(cppcoreguidelines-init-variables): always set by getNamedResource below
    const auto* data = BeatrixBinaryData::getNamedResource(logoMarkResource, size);
    // The cache decodes the PNG once for the transport bar and the window icon.
    return juce::ImageCache::getFromMemory(data, size);
}
} // namespace beatrix
