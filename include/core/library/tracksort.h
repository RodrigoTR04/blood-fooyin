/*
 * Fooyin
 * Copyright © 2023, Luke Taylor <luket@pm.me>
 *
 * Fooyin is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Fooyin is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Fooyin.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#pragma once

#include "fycore_export.h"

#include <core/scripting/scriptparser.h>
#include <core/scripting/scripttypes.h>
#include <core/track.h>
#include <utils/stringcollator.h>

#include <QString>

#include <mutex>
#include <ranges>
#include <thread>
#include <vector>

namespace Fooyin {
struct ParsedScript;
class TrackSorterPrivate;

/*!
 * Evaluates sort scripts against tracks and returns a stably sorted result.
 */
class FYCORE_EXPORT TrackSorter
{
public:
    template <typename Item>
    struct SortEntry
    {
        Item item;
        QString sortKey;
    };

    TrackSorter();
    explicit TrackSorter(LibraryInfoMap libraries);
    TrackSorter(LibraryInfoMap libraries, ScriptRegistry* registry);
    ~TrackSorter();

    /*!
     * Sorts an owned track list using a sort script string.
     * @param sort Sort script to evaluate for each track.
     * @param tracks Track list to sort. Ownership is transferred into the call.
     * @param order Sort order for the evaluated sort keys.
     * @returns A new track list sorted by the evaluated sort keys.
     */
    TrackList calcSortTracks(const QString& sort, TrackList tracks, Qt::SortOrder order = Qt::AscendingOrder);

    /*!
     * Sorts only a subset of an owned track list using a sort script string.
     *
     * Tracks outside @p indexes retain their original position. Invalid indexes
     * are ignored.
     *
     * @param sort Sort script to evaluate for each selected track.
     * @param tracks Track list containing the subset to reorder.
     * @param indexes Indexes within @p tracks to sort.
     * @param order Sort order for the evaluated sort keys.
     * @returns A copy of @p tracks with only the selected indexes reordered.
     */
    TrackList calcSortTracks(const QString& sort, TrackList tracks, const std::vector<int>& indexes,
                             Qt::SortOrder order = Qt::AscendingOrder);

    /*!
     * Sorts an owned track list using a pre-parsed sort script.
     * @param sortScript Parsed script returned by `parseSortScript()`.
     * @param tracks Track list to sort. Ownership is transferred into the call.
     * @param order Sort order for the evaluated sort keys.
     * @returns A new track list sorted by the evaluated sort keys.
     */
    TrackList calcSortTracks(const ParsedScript& sortScript, TrackList tracks,
                             Qt::SortOrder order = Qt::AscendingOrder);

    /*!
     * Sorts only a subset of an owned track list using a pre-parsed sort script.
     *
     * Tracks outside @p indexes retain their original position. Invalid indexes
     * are ignored.
     *
     * @param sortScript Parsed script returned by `parseSortScript()`.
     * @param tracks Track list containing the subset to reorder.
     * @param indexes Indexes within @p tracks to sort.
     * @param order Sort order for the evaluated sort keys.
     * @returns A copy of @p tracks with only the selected indexes reordered.
     */
    TrackList calcSortTracks(const ParsedScript& sortScript, TrackList tracks, const std::vector<int>& indexes,
                             Qt::SortOrder order = Qt::AscendingOrder);

    /*!
     * Parses a sort script once for reuse across later sort operations.
     * @param sort Sort script string.
     * @returns A parsed script suitable for the ParsedScript overloads.
     */
    ParsedScript parseSortScript(const QString& sort);

    template <typename Container, typename SortScript, typename Extractor>
    /*!
     * Evaluates sort keys for a container without reordering it.
     *
     * `Extractor` must return the track to evaluate for each item in @p items.
     * The returned entries preserve the original item and its computed sort key.
     */
    auto calcSortEntries(const SortScript& sort, const Container& items, Extractor extractor)
        -> std::vector<SortEntry<typename Container::value_type>>
    {
        using Item = Container::value_type;
        std::vector<SortEntry<Item>> entries;
        entries.reserve(items.size());

        const std::scoped_lock lock{m_parserGuard};

        ScriptContext context;
        context.libraries = &m_libraries;
        ScriptPlaylistData row;
        if constexpr(std::is_same_v<Item, PlaylistTrack>) {
            context.playlistData = &row;
        }

        const auto evaluateEntries = [&](const ParsedScript& parsedSort) {
            const size_t count     = items.size();
            const size_t hwThreads = std::max<size_t>(1, std::min<size_t>(std::thread::hardware_concurrency(), 8));

            if(count >= 2048 && hwThreads > 1 && m_registry != nullptr) {
                std::vector<QString> sortKeys(count);
                const size_t chunkSize = (count + hwThreads - 1) / hwThreads;
                std::vector<std::thread> workers;
                workers.reserve(hwThreads);

                for(size_t t = 0; t < hwThreads; ++t) {
                    const size_t begin = t * chunkSize;
                    if(begin >= count) {
                        break;
                    }
                    const size_t end = std::min(begin + chunkSize, count);
                    workers.emplace_back([&, begin, end]() {
                        ScriptParser localParser{m_registry};
                        ScriptContext localCtx;
                        localCtx.libraries = &m_libraries;
                        ScriptPlaylistData localRow;
                        if constexpr(std::is_same_v<Item, PlaylistTrack>) {
                            localCtx.playlistData = &localRow;
                        }
                        localParser.withContext(localCtx, [&]() {
                            for(size_t i = begin; i < end; ++i) {
                                const auto& item = items[i];
                                if constexpr(std::is_same_v<Item, PlaylistTrack>) {
                                    localRow.playlistId = item.playlistId;
                                    localRow.entryId    = item.entryId;
                                    localRow.trackIndex = item.indexInPlaylist;
                                }
                                const Track& track = extractor(item);
                                sortKeys[i]        = localParser.evaluate(parsedSort, track);
                            }
                        });
                    });
                }
                for(auto& w : workers) {
                    w.join();
                }
                for(size_t i = 0; i < count; ++i) {
                    entries.push_back({items[i], std::move(sortKeys[i])});
                }
                return;
            }

            m_parser.withContext(context, [&]() {
                for(const auto& item : items) {
                    if constexpr(std::is_same_v<Item, PlaylistTrack>) {
                        row.playlistId = item.playlistId;
                        row.entryId    = item.entryId;
                        row.trackIndex = item.indexInPlaylist;
                    }
                    const Track& track = extractor(item);
                    entries.push_back({item, m_parser.evaluate(parsedSort, track)});
                }
            });
        };

        if constexpr(std::is_same_v<std::remove_cvref_t<SortScript>, ParsedScript>) {
            evaluateEntries(sort);
        }
        else {
            const ParsedScript parsedSort = m_parser.parse(sort);
            evaluateEntries(parsedSort);
        }

        return entries;
    }

    template <typename Container, typename SortScript, typename Extractor>
    /*!
     * Evaluates sort keys for an owned container without reordering it.
     *
     * Unlike `calcSortEntries()`, items are moved into the returned entries.
     */
    auto calcOwnedSortEntries(const SortScript& sort, Container items, Extractor extractor)
        -> std::vector<SortEntry<typename Container::value_type>>
    {
        using Item = Container::value_type;
        std::vector<SortEntry<Item>> entries;
        entries.reserve(items.size());

        const std::scoped_lock lock{m_parserGuard};

        ScriptContext context;
        context.libraries = &m_libraries;
        ScriptPlaylistData row;
        if constexpr(std::is_same_v<Item, PlaylistTrack>) {
            context.playlistData = &row;
        }

        const auto evaluateEntries = [&](const ParsedScript& parsedSort) {
            const size_t count     = items.size();
            const size_t hwThreads = std::max<size_t>(1, std::min<size_t>(std::thread::hardware_concurrency(), 8));

            if(count >= 2048 && hwThreads > 1 && m_registry != nullptr) {
                std::vector<QString> sortKeys(count);
                const size_t chunkSize = (count + hwThreads - 1) / hwThreads;
                std::vector<std::thread> workers;
                workers.reserve(hwThreads);

                for(size_t t = 0; t < hwThreads; ++t) {
                    const size_t begin = t * chunkSize;
                    if(begin >= count) {
                        break;
                    }
                    const size_t end = std::min(begin + chunkSize, count);
                    workers.emplace_back([&, begin, end]() {
                        ScriptParser localParser{m_registry};
                        ScriptContext localCtx;
                        localCtx.libraries = &m_libraries;
                        ScriptPlaylistData localRow;
                        if constexpr(std::is_same_v<Item, PlaylistTrack>) {
                            localCtx.playlistData = &localRow;
                        }
                        localParser.withContext(localCtx, [&]() {
                            for(size_t i = begin; i < end; ++i) {
                                const auto& item = items[i];
                                if constexpr(std::is_same_v<Item, PlaylistTrack>) {
                                    localRow.playlistId = item.playlistId;
                                    localRow.entryId    = item.entryId;
                                    localRow.trackIndex = item.indexInPlaylist;
                                }
                                const Track& track = extractor(item);
                                sortKeys[i]        = localParser.evaluate(parsedSort, track);
                            }
                        });
                    });
                }
                for(auto& w : workers) {
                    w.join();
                }
                for(size_t i = 0; i < count; ++i) {
                    entries.push_back({std::move(items[i]), std::move(sortKeys[i])});
                }
                return;
            }

            m_parser.withContext(context, [&]() {
                for(auto& item : items) {
                    if constexpr(std::is_same_v<Item, PlaylistTrack>) {
                        row.playlistId = item.playlistId;
                        row.entryId    = item.entryId;
                        row.trackIndex = item.indexInPlaylist;
                    }
                    const Track& track = extractor(item);
                    entries.push_back({std::move(item), m_parser.evaluate(parsedSort, track)});
                }
            });
        };

        if constexpr(std::is_same_v<std::remove_cvref_t<SortScript>, ParsedScript>) {
            evaluateEntries(sort);
        }
        else {
            const ParsedScript parsedSort = m_parser.parse(sort);
            evaluateEntries(parsedSort);
        }

        return entries;
    }

    template <typename Container, typename SortScript, typename Extractor>
    /*!
     * Sorts an arbitrary container by evaluating a sort key for each item.
     *
     * `Extractor` must return the track to evaluate for each item in @p items.
     * The input container is copied; the returned container holds the sorted
     * items.
     */
    Container calcSortTracks(const SortScript& sort, const Container& items, Extractor extractor,
                             Qt::SortOrder order = Qt::AscendingOrder)
    {
        auto sortEntries = calcSortEntries(sort, items, extractor);
        sortSortEntries(sortEntries, order);
        return stripSortEntries<Container>(std::move(sortEntries));
    }

    template <typename Container, typename SortScript, typename Extractor>
    /*!
     * Sorts only a subset of an arbitrary container.
     *
     * Items outside @p indexes retain their original position. Invalid indexes
     * are ignored.
     */
    Container calcSortTracks(const SortScript& sortScript, const Container& items, const std::vector<int>& indexes,
                             Extractor extractor, Qt::SortOrder order = Qt::AscendingOrder)
    {
        Container sortedTracks{items};
        Container tracksToSort;

        auto validIndexes = indexes | std::views::filter([&items](int index) {
                                return (index >= 0 && index < static_cast<int>(items.size()));
                            });

        for(const int index : validIndexes) {
            tracksToSort.push_back(items.at(index));
        }

        auto sortEntries = calcSortEntries(sortScript, tracksToSort, extractor);
        sortSortEntries(sortEntries, order);
        Container sortedSubTracks = stripSortEntries<Container>(std::move(sortEntries));

        for(auto i{0}; const int index : validIndexes) {
            sortedTracks[index] = sortedSubTracks.at(i++);
        }

        return sortedTracks;
    }

private:
    template <typename Container>
    static Container stripSortEntries(std::vector<SortEntry<typename Container::value_type>> sortEntries)
    {
        Container items;
        items.reserve(sortEntries.size());

        for(auto& entry : sortEntries) {
            items.push_back(std::move(entry.item));
        }
        return items;
    }

    template <typename Item>
    static void sortSortEntries(std::vector<SortEntry<Item>>& sortEntries, Qt::SortOrder order = Qt::AscendingOrder)
    {
        const size_t count = sortEntries.size();
        if(count <= 1) {
            return;
        }

        struct KeyedIndex
        {
            std::string key;
            size_t index;
        };

        std::vector<KeyedIndex> keyed;
        keyed.resize(count);

        const size_t hwThreads = std::max<size_t>(1, std::min<size_t>(std::thread::hardware_concurrency(), 8));
        if(count >= 2048 && hwThreads > 1) {
            const size_t chunkSize = (count + hwThreads - 1) / hwThreads;
            std::vector<std::thread> workers;
            workers.reserve(hwThreads);
            for(size_t t = 0; t < hwThreads; ++t) {
                const size_t begin = t * chunkSize;
                if(begin >= count) {
                    break;
                }
                const size_t end = std::min(begin + chunkSize, count);
                workers.emplace_back([&, begin, end]() {
                    StringCollator localCollator;
                    for(size_t i = begin; i < end; ++i) {
                        localCollator.sortKey(sortEntries[i].sortKey, keyed[i].key);
                        keyed[i].index = i;
                    }
                });
            }
            for(auto& w : workers) {
                w.join();
            }
        }
        else {
            StringCollator collator;
            for(size_t i = 0; i < count; ++i) {
                collator.sortKey(sortEntries[i].sortKey, keyed[i].key);
                keyed[i].index = i;
            }
        }

        if(order == Qt::AscendingOrder) {
            std::ranges::stable_sort(keyed, [](const KeyedIndex& lhs, const KeyedIndex& rhs) {
                return lhs.key < rhs.key;
            });
        }
        else {
            std::ranges::stable_sort(keyed, [](const KeyedIndex& lhs, const KeyedIndex& rhs) {
                return lhs.key > rhs.key;
            });
        }

        std::vector<SortEntry<Item>> sorted;
        sorted.reserve(count);
        for(const auto& k : keyed) {
            sorted.push_back(std::move(sortEntries[k.index]));
        }
        sortEntries = std::move(sorted);
    }

    ScriptParser m_parser;
    ScriptRegistry* m_registry{nullptr};
    LibraryInfoMap m_libraries;
    std::mutex m_parserGuard;
};
} // namespace Fooyin
