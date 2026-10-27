#include <beatrix/model/ProductInfo.h>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("product_name_is_beatrix")
{
    CHECK(beatrix::productName() == "Beatrix");
}

TEST_CASE("product_version_is_semantic")
{
    CHECK(beatrix::productVersion().matchesWildcard("*.*.*", false));
}
