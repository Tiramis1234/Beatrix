#include <beatrix/gui/UnsavedChanges.h>

#include <functional>

namespace beatrix
{
void confirmDiscardOrSave(ProjectDocument& document, const UnsavedPrompt& prompt, const UnsavedSave& save,
                          const std::function<void()>& proceed)
{
    if (!document.isModified())
    {
        proceed();
        return;
    }

    // The callbacks may run after this function has returned, so they keep copies.
    const std::function<void(bool)> saved = [proceed](bool written)
    {
        if (written)
        {
            proceed();
        }
    };
    const std::function<void(UnsavedChoice)> answer = [save, saved, proceed](UnsavedChoice choice)
    {
        if (choice == UnsavedChoice::save)
        {
            save(saved);
        }
        else if (choice == UnsavedChoice::discard)
        {
            proceed();
        }
    };
    prompt(answer);
}
} // namespace beatrix
