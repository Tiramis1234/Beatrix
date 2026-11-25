#include <beatrix/gui/ChannelEdit.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

namespace
{
struct ChangeCounter final : beatrix::ProjectDocument::Listener
{
    void projectChanged(const beatrix::Project& /*project*/) override
    {
        ++changes;
    }

    int changes = 0;
};
} // namespace

TEST_CASE("channel_at_finds_the_channels_of_the_project")
{
    beatrix::Project project;

    CHECK(beatrix::channelAt(project, 0) == &project.channel(0));
    CHECK(beatrix::channelAt(project, 7) == &project.channel(7));
}

TEST_CASE("channel_at_is_null_outside_the_project")
{
    beatrix::Project project;
    REQUIRE(project.removeChannel(7));

    CHECK(beatrix::channelAt(project, 7) == nullptr);
    CHECK(beatrix::channelAt(project, -1) == nullptr);
}

TEST_CASE("modify_channel_changes_the_channel_through_the_document")
{
    beatrix::ProjectDocument document;
    ChangeCounter counter;
    document.addListener(&counter);

    beatrix::modifyChannel(document, 3, [](beatrix::Channel& channel) { REQUIRE(channel.setName("Bass")); });

    CHECK(document.project().channel(3).name() == "Bass");
    CHECK(counter.changes == 1);
    document.removeListener(&counter);
}

TEST_CASE("modify_channel_ignores_a_removed_channel")
{
    beatrix::ProjectDocument document;
    document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(7)); });
    const beatrix::Project before = document.project();
    ChangeCounter counter;
    document.addListener(&counter);
    bool called = false;

    beatrix::modifyChannel(document, 7, [&called](beatrix::Channel& /*channel*/) { called = true; });

    CHECK_FALSE(called);
    CHECK(document.project() == before);
    CHECK(counter.changes == 0);
    document.removeListener(&counter);
}
