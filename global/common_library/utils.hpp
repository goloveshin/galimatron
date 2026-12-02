#pragma once

// from internet
//
template <typename ... Ts>
struct overloads_t : Ts... { using Ts::operator()...; };

template <typename It>
auto subrange(const std::pair<It, It>& pair)
{
    return ranges::subrange(pair.first, pair.second);
}


namespace global
{

// calls process once for each key, on the first element of the range with that key
// key_of(element) is the key. a repeated key is skipped
//
// testing: yes (unit)
//
template <typename Range, typename Process, typename KeyOf>
void find_and_process_unique(
    Range&& range,
    Process&& process,
    KeyOf&& key_of
)
{
    using key_t = std::remove_cvref_t<std::invoke_result_t<KeyOf&, ranges::range_reference_t<Range>>>;
    std::unordered_set<key_t> seen;
    for (const auto& element : range)
    {
        if (!seen.insert(key_of(element)).second)
        {
            continue;
        }
        process(element);
    }
}

// the last element of each key, in the order those last elements stand in the range.
// key_of(element) returns std::optional<Key>. an element with no key always stays
// - a later element of the same key hides the earlier one
// - find_and_process_unique is the same grouping on the first element
//
// testing: yes (unit)
//
template <typename Key, typename Hash = std::hash<Key>, typename Range, typename KeyOf>
auto group_by_last(
    Range&& range,
    KeyOf&& key_of
)
{
    using element_t = std::remove_cvref_t<ranges::range_reference_t<Range>>;

    struct kept_t
    {
        element_t element;
        // a later element of the same key took its place
        bool is_hidden = false;
    };

    std::vector<kept_t> kept;
    std::unordered_map<Key, std::size_t, Hash> latest;
    for (const auto& element : range)
    {
        if (const auto key = key_of(element))
        {
            if (const auto earlier = latest.find(*key); earlier != latest.end())
            {
                kept[earlier->second].is_hidden = true;
            }
            latest.insert_or_assign(*key, kept.size());
        }
        kept.push_back({
            .element = element
        });
    }

    return
        kept
        | ranges::views::filter([](const kept_t& item){ return !item.is_hidden; })
        | ranges::views::transform([](const kept_t& item){ return item.element; })
        | ranges::to_vector
        ;
}

// the largest value projection(element) gives. empty for an empty range
//
// testing: yes (unit)
//
template <typename Range, typename Projection>
auto max_of(
    Range&& range,
    Projection&& projection
)
{
    using value_t = std::remove_cvref_t<std::invoke_result_t<Projection&, ranges::range_reference_t<Range>>>;

    std::optional<value_t> largest;
    for (const auto& element : range)
    {
        auto value = projection(element);
        if (!largest || *largest < value)
        {
            largest = std::move(value);
        }
    }
    return largest;
}

// joins each element of the left range with the row that lookup finds for it.
// lookup(element) returns an optional or a pointer, and an element that finds nothing is dropped.
// result(element, *found) is the joined row. the lookup runs once per element, in range order
// - the lookup is an index lookup of a container, so the join does not scan the right side
//
// testing: yes (unit)
//
template <typename Range, typename Lookup, typename Result>
auto lookup_join(
    Range&& left,
    Lookup&& lookup,
    Result&& result
)
{
    using element_ref_t = ranges::range_reference_t<Range>;
    using found_t = std::invoke_result_t<Lookup&, element_ref_t>;
    using row_t = std::remove_cvref_t<std::invoke_result_t<Result&, element_ref_t, decltype(*std::declval<found_t&>())>>;

    // not a transform and a filter: filter would run the lookup twice per element
    std::vector<row_t> rows;
    for (auto&& element : left)
    {
        auto found = lookup(element);
        if (!found)
        {
            continue;
        }
        rows.push_back(result(element, *found));
    }
    return rows;
}

}// namespace global
