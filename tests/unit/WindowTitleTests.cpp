#include <beatrix/engine/WindowTitle.h>
#include <beatrix/model/ProductInfo.h>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("window_title_contains_product_name_and_version")
{
    CHECK(beatrix::windowTitle() == beatrix::productName() + " " + beatrix::productVersion());
}

TEST_CASE("modified_window_title_ends_with_a_star")
{
    CHECK(beatrix::windowTitle(true) == beatrix::windowTitle() + " *");
    CHECK(beatrix::windowTitle(false) == beatrix::windowTitle());
}
