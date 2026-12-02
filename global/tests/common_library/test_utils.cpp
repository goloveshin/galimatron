// global
#include "global/tests/forward.hpp"

// global
#include "global/common_library/utils.hpp"


namespace global
{

namespace
{

struct record_t
{
    std::string name;
    int value;
};

}// namespace

TEST_SUITE("global/common_library/utils")
{

TEST_CASE("processes the first element of each key and skips the repeats")
{
    const std::vector<record_t> records{
        record_t{ .name = "a", .value = 1 },
        record_t{ .name = "b", .value = 2 },
        record_t{ .name = "a", .value = 3 },
        record_t{ .name = "c", .value = 4 },
        record_t{ .name = "b", .value = 5 }
    };

    std::vector<std::string> names;
    std::vector<int> values;
    std::vector<int> states;

    find_and_process_unique(
        records,
        [&](const record_t& record)
        {
            names.push_back(record.name);
            values.push_back(record.value);
            states.push_back(record.value * 2);
        },
        [](const record_t& record)
        {
            return record.name;
        }
    );

    CHECK(names == std::vector<std::string>{ "a", "b", "c" });
    CHECK(values == std::vector<int>{ 1, 2, 4 });
    CHECK(states == std::vector<int>{ 2, 4, 8 });
}

TEST_CASE("does nothing for an empty range")
{
    bool is_called = false;

    find_and_process_unique(
        std::vector<int>{},
        [&](const int){ is_called = true; },
        [](const int value){ return value; }
    );

    CHECK_FALSE(is_called);
}

TEST_CASE("group_by_last keeps the last element of each key in the order of those elements")
{
    const std::vector<record_t> records{
        record_t{ .name = "a", .value = 1 },
        record_t{ .name = "b", .value = 2 },
        record_t{ .name = "a", .value = 3 },
        record_t{ .name = "c", .value = 4 },
        record_t{ .name = "b", .value = 5 }
    };

    const auto kept = group_by_last<std::string>(
        records,
        [](const record_t& record)
        {
            return std::optional<std::string>{ record.name };
        }
    );

    const auto values =
        kept
        | ranges::views::transform([](const record_t& record){ return record.value; })
        | ranges::to_vector
        ;
    CHECK(values == std::vector<int>{ 3, 4, 5 });
}

TEST_CASE("group_by_last keeps every element that has no key")
{
    const std::vector<int> values{ 1, 2, 3, 4, 5, 6 };

    // an odd value has no key. an even value keys on its remainder of 4
    const auto kept = group_by_last<int>(
        values,
        [](const int value)
        {
            return value % 2 == 0 ? std::optional<int>{ value % 4 } : std::optional<int>{};
        }
    );

    // 2 and 6 share the key 2, so 6 replaces 2. 4 has the key 0
    CHECK(kept == std::vector<int>{ 1, 3, 4, 5, 6 });
}

TEST_CASE("group_by_last returns nothing for an empty range")
{
    const auto kept = group_by_last<int>(
        std::vector<int>{},
        [](const int value){ return std::optional<int>{ value }; }
    );

    CHECK(kept.empty());
}

TEST_CASE("max_of gives the largest projected value")
{
    const std::vector<record_t> records{
        record_t{ .name = "a", .value = 7 },
        record_t{ .name = "b", .value = 9 },
        record_t{ .name = "c", .value = 4 }
    };

    const auto largest = max_of(records, [](const record_t& record){ return record.value; });

    REQUIRE(largest.has_value());
    CHECK(*largest == 9);
}

TEST_CASE("max_of is empty for an empty range")
{
    const auto largest = max_of(std::vector<int>{}, [](const int value){ return value; });

    CHECK_FALSE(largest.has_value());
}

TEST_CASE("lookup_join drops the elements that find nothing and keeps the range order")
{
    const std::map<std::string, int> prices{ { "a", 10 }, { "c", 30 } };
    const std::vector<std::string> names{ "c", "b", "a" };

    const auto rows = lookup_join(
        names,
        [&](const std::string& name) -> std::optional<int>
        {
            const auto found = prices.find(name);
            if (found == prices.end())
            {
                return {};
            }
            return found->second;
        },
        [](const std::string& name, const int price)
        {
            return std::format("{}={}", name, price);
        }
    );

    CHECK(rows == std::vector<std::string>{ "c=30", "a=10" });
}

TEST_CASE("lookup_join runs the lookup once per element")
{
    const std::vector<int> values{ 1, 2, 3 };
    int calls = 0;

    const auto rows = lookup_join(
        values,
        [&](const int value) -> std::optional<int>
        {
            ++calls;
            return value > 1 ? std::optional<int>{ value * 10 } : std::optional<int>{};
        },
        [](const int, const int found){ return found; }
    );

    CHECK(calls == 3);
    CHECK(rows == std::vector<int>{ 20, 30 });
}

}// TEST_SUITE

}// namespace global
