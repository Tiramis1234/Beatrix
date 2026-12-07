#pragma once

#include <beatrix/model/ProjectDocument.h>

#include <cstdint>
#include <functional>

namespace beatrix
{
enum class UnsavedChoice : std::uint8_t
{
    save,
    discard,
    cancel
};

// Asks the user what to do with the unsaved changes and calls answer with the choice, now or later (ADR-0049).
// MainComponent uses an AlertWindow; tests inject one that answers at once.
using UnsavedPrompt = std::function<void(const std::function<void(UnsavedChoice)>& answer)>;
// Saves the project and calls done with whether it was written, now or after a Save As dialog.
using UnsavedSave = std::function<void(const std::function<void(bool saved)>& done)>;

// Before an action that drops the project (closing, opening another): an unmodified project goes ahead at once.
// Otherwise the prompt asks: Save calls proceed only after a successful save, Discard calls it at once, and Cancel
// (or a failed save) leaves everything as it was.
void confirmDiscardOrSave(ProjectDocument& document, const UnsavedPrompt& prompt, const UnsavedSave& save,
                          const std::function<void()>& proceed);
} // namespace beatrix
