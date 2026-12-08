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
    // Set by getNamedResource. Value-initialised rather than "= 0": Mull would change that constant in a value that is
    // overwritten anyway, a mutant no test can kill.
    int size{};
    const auto* data = BeatrixBinaryData::getNamedResource(logoMarkResource, size);
    // The cache decodes the PNG once for the transport bar and the window icon.
    return juce::ImageCache::getFromMemory(data, size);
}
} // namespace beatrix
