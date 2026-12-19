#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ChannelEdit.h>
#include <beatrix/gui/ChannelRack.h>
#include <beatrix/model/Channel.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <utility>

namespace beatrix
{
namespace
{
constexpr int sidePadding = 20;
constexpr int labelColumnWidth = 250;
constexpr int headerHeight = 44;
constexpr int patternRowHeight = headerHeight / 2; // the pattern label above the step numbers
constexpr int footerHeight = 28;                   // under the rows, for the Add channel button
// A column is never narrower than this; a rack that cannot give every column this much scrolls sideways. The main
// window's minimum size gives 16 columns 41 px, so the default pattern does not scroll.
constexpr int minCellWidth = 32;
constexpr int stepSelectorWidth = 100;
constexpr int stepSelectorHeight = 20;
// A row is never shorter than this; a rack that cannot give every row this much scrolls. The main window's minimum
// size gives the rows 29 px, so the default view does not scroll.
constexpr int minRowHeight = 28;
constexpr int scrollBarThickness = 10;
constexpr int addButtonWidth = 130;
constexpr int addButtonHeight = 22;
constexpr int cellGap = 4;
constexpr int groupGap = 10; // before steps 5, 9 and 13, so the groups of four stand apart
constexpr int cellMarginY = 8;
constexpr int numberWidth = 20;
constexpr int numberGap = 8;
constexpr int tagWidth = 40;
constexpr int tagGap = 10;
constexpr int tagHeight = 16;
constexpr float numberFontHeight = 11.0F;
constexpr float nameFontHeight = 15.0F;
constexpr float stepNumberFontHeight = 10.0F;
constexpr float tagFontHeight = 10.0F;
constexpr float tagCornerSize = 4.0F;
constexpr float titleFontHeight = 14.0F;
constexpr float patternFontHeight = 11.0F;
constexpr int refreshRateHz = 30;
constexpr float dropHighlightAlpha = 0.15F;
// The audio files a channel's sampler loads (SampleLoader); hasFileExtension ignores the letter case.
constexpr const char* supportedSampleExtensions = "wav;aiff;aif;flac";

// The playhead moves on the audio thread, so the GUI polls it. Anything outside the pattern is no highlight.
int highlightedStepOf(const Transport& transport, int stepCount)
{
    const int step = transport.playheadStep();
    return step >= 0 && step < stepCount ? step : -1;
}

constexpr int gapBefore(int step)
{
    jassert(step >= 1); // step 0 is the first column, so there is no gap before it
    return (step % stepsPerGroup) == 0 ? groupGap : cellGap;
}

constexpr int gapsWidth(int stepCount)
{
    int width = 0;
    for (int step = 1; step < stepCount; ++step)
    {
        width += gapBefore(step);
    }
    return width;
}

// The project has one pattern of sixteenth steps, so only the channel count changes.
juce::String patternText(const Project& project)
{
    const juce::String prefix(juce::CharPointer_UTF8("Pattern 1 \xc2\xb7 1/16 \xc2\xb7 "));
    return prefix + juce::String(project.channelCount()) + " / " + juce::String(Project::maxChannels) + " channels";
}

juce::String tagText(InstrumentType type)
{
    return type == InstrumentType::synth ? "SYN" : "SMP";
}

// The SMP / SYN tag of a channel: an outlined rounded box with monospaced text.
class InstrumentTag final : public juce::Button
{
public:
    InstrumentTag() : juce::Button("instrument tag")
    {
        setColour(juce::TextButton::textColourOffId, colours::muted);
    }

    void paintButton(juce::Graphics& g, bool /*highlighted*/, bool /*down*/) override
    {
        const auto bounds = getLocalBounds().toFloat();
        g.setColour(colours::line);
        g.drawRoundedRectangle(bounds.reduced(0.5F), tagCornerSize, 1.0F);
        g.setColour(findColour(juce::TextButton::textColourOffId));
        g.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, tagFontHeight, juce::Font::plain));
        g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred, false);
    }

private:
    JUCE_LEAK_DETECTOR(InstrumentTag)
};

// The name of a channel: edited with a double click, and a right click asks the rack for its menu.
class NameLabel final : public juce::Label
{
public:
    void setContextMenuHandler(std::function<void()> handler)
    {
        onContextMenu_ = std::move(handler);
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        if (event.mods.isPopupMenu() && onContextMenu_)
        {
            onContextMenu_();
            return;
        }
        juce::Component::mouseDown(event);
    }

private:
    std::function<void()> onContextMenu_;

    JUCE_LEAK_DETECTOR(NameLabel)
};
} // namespace

ChannelRack::ChannelRack(ProjectDocument& document, Transport& transport)
    : document_(document), transport_(transport),
      highlightedStep_(highlightedStepOf(transport, document.project().stepCount()))
{
    // Named, not temporaries, so the setter lines hold no temporary destructor for Mull to remove instead of the call.
    const juce::String titleId("rackTitle");
    const juce::String titleText("Channel rack");
    const juce::Font titleFont(juce::FontOptions(BeatrixLookAndFeel::uiFontName, titleFontHeight, juce::Font::bold));
    title_.setComponentID(titleId);
    title_.setText(titleText, juce::dontSendNotification);
    title_.setFont(titleFont);
    title_.setColour(juce::Label::textColourId, colours::cream);
    title_.setJustificationType(juce::Justification::centredLeft);
    title_.setBorderSize({});
    addAndMakeVisible(title_);

    const juce::String patternId("patternLabel");
    const juce::Font patternFont(
        juce::FontOptions(BeatrixLookAndFeel::monoFontName, patternFontHeight, juce::Font::plain));
    patternLabel_.setComponentID(patternId);
    const auto pattern = patternText(document_.project());
    patternLabel_.setText(pattern, juce::dontSendNotification);
    patternLabel_.setFont(patternFont);
    patternLabel_.setColour(juce::Label::textColourId, colours::muted);
    patternLabel_.setJustificationType(juce::Justification::centredRight);
    patternLabel_.setBorderSize({});
    addAndMakeVisible(patternLabel_);

    // The numbers sit in a strip over the whole header, so they clip there when the columns scroll sideways.
    stepNumbersStrip_.setComponentID("stepNumbers");
    stepNumbersStrip_.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(stepNumbersStrip_);

    stepCount_.setComponentID("stepCount");
    for (const int steps : Project::allowedStepCounts)
    {
        stepCount_.addItem(juce::String(steps) + " steps", steps);
    }
    stepCount_.setWantsKeyboardFocus(false);
    stepCount_.onChange = [this]
    {
        const auto steps = stepCount_.getSelectedId();
        document_.modify([steps](Project& project) { project.setStepCount(steps); });
    };
    addAndMakeVisible(stepCount_);

    addChannel_.setComponentID("addChannel");
    addChannel_.onClick = [this] { document_.modify([](Project& project) { project.addChannel(); }); };
    rowsContent_.addAndMakeVisible(addChannel_);

    // A vertical scrollbar only while the rows overflow; the arrow keys stay free for the main window.
    const juce::String viewportId("rackRows");
    rowsViewport_.setComponentID(viewportId);
    rowsViewport_.setViewedComponent(&rowsContent_, false);
    rowsViewport_.setScrollBarsShown(true, true);
    rowsViewport_.setScrollBarThickness(scrollBarThickness);
    rowsViewport_.setWantsKeyboardFocus(false);
    rowsViewport_.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, colours::muted);
    rowsViewport_.getHorizontalScrollBar().setColour(juce::ScrollBar::thumbColourId, colours::muted);
    rowsViewport_.onScrolled = [this] { positionStepNumbers(); };
    addAndMakeVisible(rowsViewport_);
    rebuildRows(document_.project());
    refreshAddButton(document_.project());
    document_.addListener(this);
    // The playhead moves on the audio thread; polling at about 30 Hz keeps the highlight in step (architecture.md).
    startTimerHz(refreshRateHz);
}

ChannelRack::~ChannelRack()
{
    document_.removeListener(this);
}

void ChannelRack::setInstrumentTagHandler(InstrumentTagHandler handler)
{
    onInstrumentTag_ = std::move(handler);
}

int ChannelRack::highlightedStep() const
{
    return highlightedStep_;
}

const juce::Label& ChannelRack::title() const
{
    return title_;
}

const juce::Label& ChannelRack::patternLabel() const
{
    return patternLabel_;
}

juce::Component& ChannelRack::stepCell(int channel, int step)
{
    jassert(channel >= 0 && channel < static_cast<int>(rows_.size()));
    jassert(step >= 0 && step < stepCount());
    return *rows_.at(static_cast<std::size_t>(channel)).cells.at(static_cast<std::size_t>(step));
}

juce::Component& ChannelRack::instrumentTag(int channel)
{
    jassert(channel >= 0 && channel < static_cast<int>(rows_.size()));
    return *rows_.at(static_cast<std::size_t>(channel)).tag;
}

juce::Label& ChannelRack::channelName(int channel)
{
    jassert(channel >= 0 && channel < static_cast<int>(rows_.size()));
    return *rows_.at(static_cast<std::size_t>(channel)).name;
}

juce::Viewport& ChannelRack::rowsViewport()
{
    return rowsViewport_;
}

juce::Button& ChannelRack::addChannelButton()
{
    return addChannel_;
}

void ChannelRack::removeChannel(int channelIndex)
{
    document_.modify([channelIndex](Project& project) { project.removeChannel(channelIndex); });
}

void ChannelRack::clearChannelSteps(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= document_.project().channelCount())
    {
        return;
    }
    // A channel with no steps on stays equal, so the document notifies no one.
    document_.modify([channelIndex](Project& project) { project.channel(channelIndex).pattern().clear(); });
}

juce::PopupMenu ChannelRack::channelMenu(int channel)
{
    juce::PopupMenu menu;
    menu.addItem("Clear steps",
                 [rack = SafePointer<ChannelRack>(this), channel]
                 {
                     if (rack != nullptr)
                     {
                         rack->clearChannelSteps(channel);
                     }
                 });
    const bool canRemove = rows_.size() > 1;
    menu.addItem("Remove channel", canRemove, false,
                 [rack = SafePointer<ChannelRack>(this), channel]
                 {
                     if (rack != nullptr)
                     {
                         rack->removeChannel(channel);
                     }
                 });
    return menu;
}

void ChannelRack::paint(juce::Graphics& g)
{
    if (dropTarget_ < 0)
    {
        return;
    }
    // The whole row, from edge to edge, so the label column and the cells read as one target. A scrolled row may be
    // partly above the viewport, and the highlight must not reach into the header.
    const auto height = rowHeight();
    g.reduceClipRegion(rowsViewport_.getBounds());
    g.setColour(colours::accent.withAlpha(dropHighlightAlpha));
    g.fillRect(0, headerHeight + (dropTarget_ * height) - rowsViewport_.getViewPositionY(), getWidth(), height);
}

bool ChannelRack::isInterestedInFileDrag(const juce::StringArray& files)
{
    return files.size() == 1 && juce::File(files[0]).hasFileExtension(supportedSampleExtensions);
}

void ChannelRack::fileDragEnter(const juce::StringArray& files, int /*x*/, int y)
{
    setDropTarget(isInterestedInFileDrag(files) ? channelAt(y) : -1);
}

void ChannelRack::fileDragMove(const juce::StringArray& files, int x, int y)
{
    fileDragEnter(files, x, y);
}

void ChannelRack::fileDragExit(const juce::StringArray& /*files*/)
{
    setDropTarget(-1);
}

void ChannelRack::filesDropped(const juce::StringArray& files, int /*x*/, int y)
{
    setDropTarget(-1);
    const int channel = isInterestedInFileDrag(files) ? channelAt(y) : -1;
    if (channel < 0)
    {
        return;
    }
    const juce::File file(files[0]);
    const auto& path = file.getFullPathName();
    const auto name = file.getFileNameWithoutExtension();
    // Named, not a temporary, so Mull removes the call rather than the function's destructor.
    const std::function<void(Channel&)> loadSample = [&path, &name](Channel& model)
    {
        auto sampler = model.sampler();
        sampler.samplePath = path;
        model.setSampler(sampler);
        model.setInstrument(InstrumentType::sampler);
        model.setName(name);
    };
    modifyChannel(document_, channel, loadSample);
}

int ChannelRack::dropTargetChannel() const
{
    return dropTarget_;
}

void ChannelRack::RowsViewport::visibleAreaChanged(const juce::Rectangle<int>& newVisibleArea)
{
    juce::Viewport::visibleAreaChanged(newVisibleArea);
    if (onScrolled)
    {
        onScrolled();
    }
}

int ChannelRack::stepCount() const
{
    return static_cast<int>(stepNumbers_.size());
}

int ChannelRack::minimumContentWidth() const
{
    return (2 * sidePadding) + labelColumnWidth + gapsWidth(stepCount()) + (stepCount() * minCellWidth);
}

int ChannelRack::horizontalBarHeight() const
{
    return minimumContentWidth() > getWidth() ? scrollBarThickness : 0;
}

void ChannelRack::positionStepNumbers()
{
    const auto offset = rowsViewport_.getViewPositionX();
    for (std::size_t step = 0; step < stepNumbers_.size() && step < columnLefts_.size(); ++step)
    {
        stepNumbers_[step]->setBounds(columnLefts_[step] - offset, patternRowHeight, columnWidths_[step],
                                      headerHeight - patternRowHeight);
    }
}

int ChannelRack::rowHeight() const
{
    // At construction the rack has no size yet; the layout follows with the first resize.
    if (getHeight() <= headerHeight + footerHeight)
    {
        return 0;
    }
    const auto rows = static_cast<int>(rows_.size());
    jassert(rows > 0); // a Project always has a channel, but the division relies on it
    // The rows share the viewport between them, but a short rack does not squeeze them below the minimum. A horizontal
    // scrollbar takes its height from the viewport.
    return std::max(minRowHeight, (getHeight() - headerHeight - horizontalBarHeight() - footerHeight) / rows);
}

int ChannelRack::contentHeight() const
{
    // The rows that share the viewport leave the remainder to the footer; rows at the minimum overflow it.
    return std::max(getHeight() - headerHeight - horizontalBarHeight(),
                    (static_cast<int>(rows_.size()) * rowHeight()) + footerHeight);
}

int ChannelRack::channelAt(int y) const
{
    const auto height = rowHeight();
    if (height == 0 || y < headerHeight)
    {
        return -1;
    }
    const auto channel = (y - headerHeight + rowsViewport_.getViewPositionY()) / height;
    return channel < static_cast<int>(rows_.size()) ? channel : -1;
}

void ChannelRack::setDropTarget(int channel)
{
    if (channel == dropTarget_)
    {
        return;
    }
    dropTarget_ = channel;
    repaint();
}

void ChannelRack::resized()
{
    const auto height = rowHeight();
    rowsViewport_.setBounds(0, headerHeight, getWidth(), std::max(0, getHeight() - headerHeight));
    // The scrollbars, when the rows or the columns overflow, take room from the rows. The header uses the width the
    // vertical one leaves, so the step numbers stay over their columns.
    const auto minimumWidth = minimumContentWidth();
    auto visibleWidth = getWidth();
    if (height > 0)
    {
        rowsContent_.setSize(std::max(getWidth(), minimumWidth), contentHeight());
        visibleWidth = rowsViewport_.getMaximumVisibleWidth();
        rowsContent_.setSize(std::max(visibleWidth, minimumWidth), contentHeight());
    }
    const auto contentWidth = std::max(visibleWidth, minimumWidth);

    // The header stays in the visible width; the columns use the content width, which is wider when they scroll.
    auto headerArea = juce::Rectangle<int>(0, 0, visibleWidth, getHeight()).reduced(sidePadding, 0);
    const auto headerLabels = headerArea.removeFromLeft(labelColumnWidth);
    title_.setBounds(headerLabels.withHeight(patternRowHeight));      // on one line with the pattern label
    patternLabel_.setBounds(headerArea.withHeight(patternRowHeight)); // over the step numbers, ending with the grid
    stepNumbersStrip_.setBounds(0, 0, visibleWidth, headerHeight);
    const auto selectorRow = headerHeight - patternRowHeight;
    stepCount_.setBounds(headerLabels.getX(), patternRowHeight + ((selectorRow - stepSelectorHeight) / 2),
                         stepSelectorWidth, stepSelectorHeight);

    if (height == 0)
    {
        return;
    }

    auto stepsArea = juce::Rectangle<int>(0, 0, contentWidth, getHeight()).reduced(sidePadding, 0);
    const auto labelColumn = stepsArea.removeFromLeft(labelColumnWidth);
    const auto steps = stepCount();
    const auto rows = static_cast<int>(rows_.size());
    const auto available = stepsArea.getWidth() - gapsWidth(steps);

    // Share the width available to the cells across the columns, so the last cell ends at the padding.
    columnLefts_.assign(static_cast<std::size_t>(steps), stepsArea.getX());
    columnWidths_.assign(static_cast<std::size_t>(steps), 0);
    for (int step = 0; step < steps; ++step)
    {
        const auto index = static_cast<std::size_t>(step);
        columnWidths_[index] = (((step + 1) * available) / steps) - ((step * available) / steps);
        if (step > 0)
        {
            columnLefts_[index] = columnLefts_[index - 1] + columnWidths_[index - 1] + gapBefore(step);
        }
    }
    positionStepNumbers();

    for (int channel = 0; channel < rows; ++channel)
    {
        const auto rowTop = channel * height; // in the scrolled content, which starts under the header
        auto& row = rows_[static_cast<std::size_t>(channel)];

        auto labels = labelColumn.withY(rowTop).withHeight(height);
        row.number->setBounds(labels.removeFromLeft(numberWidth));
        labels.removeFromLeft(numberGap);
        row.tag->setBounds(labels.removeFromRight(tagWidth).withSizeKeepingCentre(tagWidth, tagHeight));
        labels.removeFromRight(tagGap);
        row.name->setBounds(labels);

        for (int step = 0; step < steps; ++step)
        {
            const auto index = static_cast<std::size_t>(step);
            row.cells[index]->setBounds(columnLefts_[index], rowTop + cellMarginY, columnWidths_[index],
                                        height - (cellMarginY * 2));
        }
    }

    // The button sits under the last row, at the left of the label column, in the space the rows leave.
    const auto rowsBottom = rows * height;
    auto footer = labelColumn.withY(rowsBottom).withHeight(contentHeight() - rowsBottom);
    addChannel_.setBounds(footer.removeFromLeft(addButtonWidth).withSizeKeepingCentre(addButtonWidth, addButtonHeight));
}
void ChannelRack::timerCallback()
{
    refreshPlayhead();
}

void ChannelRack::refreshPlayhead()
{
    const auto step = highlightedStepOf(transport_, document_.project().stepCount());
    if (step == highlightedStep_)
    {
        return; // the playhead did not move, so nothing repaints
    }
    highlightedStep_ = step;

    // Only the cells of the old and the new column change; setPlayhead leaves the others alone.
    for (auto& row : rows_)
    {
        for (std::size_t stepIndex = 0; stepIndex < row.cells.size(); ++stepIndex)
        {
            row.cells[stepIndex]->setPlayhead(static_cast<int>(stepIndex) == highlightedStep_);
        }
    }
}

void ChannelRack::projectChanged(const Project& project)
{
    refreshAddButton(project);
    // Named, not a temporary, so Mull removes the call rather than the string's destructor.
    const auto pattern = patternText(project);
    patternLabel_.setText(pattern, juce::dontSendNotification);
    if (project.channelCount() != static_cast<int>(rows_.size()) || project.stepCount() != stepCount())
    {
        rebuildRows(project);
        return;
    }

    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        refreshRow(project, channel);
    }
}

void ChannelRack::refreshRow(const Project& project, int channel)
{
    const auto& model = project.channel(channel);
    auto& row = rows_.at(static_cast<std::size_t>(channel));

    // Label::setText closes an open editor, so a change from elsewhere must not throw away what the user typed.
    if (!row.name->isBeingEdited())
    {
        row.name->setText(model.name(), juce::dontSendNotification);
    }
    row.tag->setButtonText(tagText(model.instrument()));

    for (int step = 0; step < project.stepCount(); ++step)
    {
        auto& cell = *row.cells.at(static_cast<std::size_t>(step));
        cell.setStepOn(model.pattern().isStepOn(step));
        cell.setPlayhead(step == highlightedStep_); // a rebuilt row keeps the highlight of the playing column
    }
}

void ChannelRack::toggleStep(int channel, int step)
{
    document_.modify([channel, step](Project& project) { project.channel(channel).pattern().toggleStep(step); });
}

void ChannelRack::renameChannel(int channel)
{
    const auto name = rows_.at(static_cast<std::size_t>(channel)).name->getText();
    document_.modify([channel, &name](Project& project) { project.channel(channel).setName(name); });
    // A rejected (empty) name leaves the project as it was, so no listener runs; show the kept name again.
    refreshRow(document_.project(), channel);
}

void ChannelRack::showChannelMenu(int channel)
{
    channelMenu(channel).showMenuAsync(
        juce::PopupMenu::Options().withTargetComponent(rows_.at(static_cast<std::size_t>(channel)).name.get()));
}

void ChannelRack::refreshAddButton(const Project& project)
{
    addChannel_.setEnabled(project.channelCount() < Project::maxChannels);
}

void ChannelRack::rebuildRows(const Project& project)
{
    setDropTarget(-1); // the highlighted row may be gone
    rows_.clear();

    const auto steps = project.stepCount();
    stepNumbers_.clear();
    for (int step = 0; step < steps; ++step)
    {
        // Every fourth step number is bold, so the beats of the bar stand out.
        const auto everyFourth = (step % stepsPerGroup) == 0;
        auto number = std::make_unique<juce::Label>();
        number->setComponentID("stepNumber" + juce::String(step));
        number->setText(juce::String(step + 1), juce::dontSendNotification);
        number->setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, stepNumberFontHeight,
                                          everyFourth ? juce::Font::bold : juce::Font::plain));
        number->setColour(juce::Label::textColourId, everyFourth ? colours::cream : colours::muted);
        number->setJustificationType(juce::Justification::centred);
        stepNumbersStrip_.addAndMakeVisible(*number);
        stepNumbers_.push_back(std::move(number));
    }
    stepCount_.setSelectedId(steps, juce::dontSendNotification);

    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        Row row;

        row.number = std::make_unique<juce::Label>();
        row.number->setComponentID("channelNumber" + juce::String(channel));
        row.number->setText(juce::String(channel + 1).paddedLeft('0', 2), juce::dontSendNotification);
        row.number->setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, numberFontHeight, juce::Font::plain));
        row.number->setColour(juce::Label::textColourId, colours::muted);
        row.number->setJustificationType(juce::Justification::centredLeft);

        auto name = std::make_unique<NameLabel>();
        name->setContextMenuHandler([this, channel] { showChannelMenu(channel); });
        row.name = std::move(name);
        row.name->setFont(juce::FontOptions(BeatrixLookAndFeel::uiFontName, nameFontHeight, juce::Font::plain));
        row.name->setColour(juce::Label::textColourId, colours::cream);
        row.name->setJustificationType(juce::Justification::centredLeft);
        row.name->setEditable(false, true, false); // double-click edits; losing focus confirms, like the tempo
        row.name->onTextChange = [this, channel] { renameChannel(channel); };

        row.tag = std::make_unique<InstrumentTag>();
        row.tag->setTitle("Channel " + juce::String(channel + 1) + " instrument");
        row.tag->onClick = [this, channel]
        {
            if (onInstrumentTag_)
            {
                onInstrumentTag_(channel);
            }
        };

        for (int step = 0; step < steps; ++step)
        {
            auto& cell = row.cells.emplace_back(std::make_unique<StepCell>(step));
            cell->setTitle("Channel " + juce::String(channel + 1) + " step " + juce::String(step + 1));
            cell->onClick = [this, channel, step] { toggleStep(channel, step); };
        }

        rowsContent_.addAndMakeVisible(*row.number);
        rowsContent_.addAndMakeVisible(*row.name);
        rowsContent_.addAndMakeVisible(*row.tag);
        for (const auto& cell : row.cells)
        {
            rowsContent_.addAndMakeVisible(*cell);
        }
        rows_.push_back(std::move(row));
    }

    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        refreshRow(project, channel);
    }
    resized();
}
} // namespace beatrix
