/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _MODEL_READING_HH_
#define _MODEL_READING_HH_

#include <algorithm>
#include <atomic>
#include <future>
#include <list>
#include <thread>
#include <vector>

#include <DLFLObject.hh>

using namespace DLFL;

/*!
	\file ModelReading.hh
	\brief Reads the faces, edges and vertices of a large model quickly, for the
	picking and for the drawing
*/

// The faces, edges and corners of a large model are all over the memory, and each
// is only found through the one before: reading them one by one is mostly waiting.
// So a number of faces or edges is read side by side first, when the processor can
// wait for all of them at once. That makes a click several times as fast.
const int sideBySide = 64;
inline std::atomic<size_t> alreadyRead; // so that the compiler doesn't leave the reading out

inline void readAhead(DLFLFacePtr *faces, int n) {
	DLFLFaceVertexPtr corners[sideBySide];
	size_t sum = 0;
	for ( int i = 0; i < n; i++ ) corners[i] = faces[i]->front();
	// The first corners are enough for most faces
	for ( int step = 0; step < 4; step++ ) {
		DLFLVertexPtr vertices[sideBySide];
		for ( int i = 0; i < n; i++ ) {
			vertices[i] = corners[i] ? corners[i]->vertex : NULL;
			corners[i] = corners[i] ? corners[i]->next() : NULL;
		}
		for ( int i = 0; i < n; i++ ) if ( vertices[i] ) sum += vertices[i]->coords[0] != 0;
	}
	alreadyRead.store(sum, std::memory_order_relaxed);
}

inline void readAhead(DLFLEdgePtr *edges, int n) {
	DLFLFaceVertexPtr ends[2*sideBySide];
	DLFLVertexPtr vertices[2*sideBySide];
	size_t sum = 0;
	for ( int i = 0; i < n; i++ ) edges[i]->getFaceVertexPointers(ends[2*i], ends[2*i + 1]);
	for ( int i = 0; i < 2*n; i++ ) vertices[i] = ends[i] ? ends[i]->vertex : NULL;
	for ( int i = 0; i < 2*n; i++ ) if ( vertices[i] ) sum += vertices[i]->coords[0] != 0;
	alreadyRead.store(sum, std::memory_order_relaxed);
}

// The items of a list. It is read from both ends at once, for the same reason.
template <class T> std::vector<T> itemsOf(const std::list<T>& list) {
	std::vector<T> items(list.size());
	size_t first = 0, last = items.size();
	auto forwards = list.begin();
	auto backwards = list.end();
	while ( last - first >= 2 ) {
		items[first++] = *forwards++;
		items[--last] = *--backwards;
	}
	if ( first < last ) items[first] = *forwards;
	return items;
}

inline void readAhead(DLFLVertexPtr *vertices, int n) {
	size_t sum = 0;
	for ( int i = 0; i < n; i++ ) sum += vertices[i]->coords[0] != 0;
	alreadyRead.store(sum, std::memory_order_relaxed);
}

// Calls read(items, how many, result) for all items, some at a time and in their
// order. The items of a large model are divided among some threads, each with a
// result of its own: these are returned in the order of the items. How they are
// divided only depends on the number of items. read may only read the model.
template <class Result, class T, class Read> std::vector<Result> readInParts(const std::vector<T>& items, const Read& read) {
	const auto readFrom = [&](size_t from, size_t to) {
		Result result{};
		T some[sideBySide];
		for ( size_t i = from; i < to; i += sideBySide ) {
			const int n = int(std::min<size_t>(sideBySide, to - i));
			std::copy(items.begin() + i, items.begin() + i + n, some);
			readAhead(some, n);
			read(some, n, result);
		}
		return result;
	};
	const size_t enough = 10000; // for a thread: with less, starting it takes longer than it saves
	const size_t parts = std::max<size_t>(1, std::min<size_t>(std::min<size_t>(8, std::max(1u, std::thread::hardware_concurrency())), items.size()/enough));
	std::vector<std::future<Result>> others;
	for ( size_t i = 1; i < parts; i++ )
		others.push_back(std::async(std::launch::async, readFrom, items.size()*i/parts, items.size()*(i + 1)/parts));
	std::vector<Result> results;
	results.push_back(readFrom(0, items.size()/parts));
	for ( auto& other : others ) results.push_back(other.get());
	return results;
}

#endif /* _MODEL_READING_HH_ */
