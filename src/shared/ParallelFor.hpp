/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

// Calls function(index) for every index below count, on all cores.
// std::execution::par is no replacement: with libstdc++ it runs on one core without a message
// when TBB is not installed on the computer the tools are built on.
template<typename Function>
void parallelFor(size_t count, Function const& function)
{
    size_t const threadCount = std::min<size_t>(count, std::max(1u, std::thread::hardware_concurrency()));

    std::atomic<size_t> next{ 0 };
    std::exception_ptr firstError;
    std::mutex errorMutex;

    auto const work = [&]()
    {
        try
        {
            for (size_t index = next++; index < count; index = next++)
                function(index);
        }
        catch (...)
        {
            next = count;
            std::lock_guard<std::mutex> const lock(errorMutex);
            if (!firstError)
                firstError = std::current_exception();
        }
    };

    std::vector<std::thread> threads;
    for (size_t i = 1; i < threadCount; ++i)
        threads.emplace_back(work);
    work();
    for (std::thread& thread : threads)
        thread.join();

    if (firstError)
        std::rethrow_exception(firstError);
}
