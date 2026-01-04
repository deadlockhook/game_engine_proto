#include <types.h>
#include <platform.h>
#include "interface_libs.h"
#include <thread>
#include <vector>
#include <chrono>
#include <random>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <iostream>

int main()
{
	__init_debug_interface();
	__perc_malloc_init();

	//malloc vs perc_alloc test
	const u32 thread_count = std::max<u32>(2u, std::thread::hardware_concurrency() ? std::thread::hardware_concurrency() : 2u);
	const u32 iterations = 15000;
	const u32 sample_limit = 1024;

	auto run_suite = [&](bool use_custom, const char* label) -> std::pair<long long, u64>
		{
			std::atomic<u64> failures = 0;
			std::vector<std::thread> threads;
			auto start = std::chrono::high_resolution_clock::now();
			for (u32 t = 0; t < thread_count; ++t)
			{
				threads.emplace_back([&, t]()
					{
						std::mt19937_64 rng((u64)std::chrono::high_resolution_clock::now().time_since_epoch().count() + (u64)t * 7919ull);
						std::uniform_int_distribution<u64> size_dist(8ull, 65536ull);
						std::uniform_int_distribution<int> op_dist(0, 9);
						std::vector<void*> ptrs;
						std::vector<u64> sizes;
						std::vector<u8> patterns;
						ptrs.reserve(sample_limit);
						sizes.reserve(sample_limit);
						patterns.reserve(sample_limit);

						for (u32 i = 0; i < iterations; ++i)
						{
							int op = op_dist(rng);
							if (op < 6 || ptrs.empty())
							{
								u64 sz = size_dist(rng);
								void* p = use_custom ? __perc_alloc(sz) : std::malloc(sz);
								if (!p)
								{
									++failures;
									continue;
								}
								u8 pattern = (u8)(i ^ t);
								std::memset(p, pattern, sz);
								if (use_custom && __perc_get_allocation_size(p) < sz)
								{
									++failures;
								}
								if (ptrs.size() >= sample_limit)
								{
									u64 idx = rng() % ptrs.size();
									u8 expect = patterns[idx];
									u64 verify_size = sizes[idx];
									u8* data = (u8*)ptrs[idx];
									for (u64 b = 0; b < verify_size; ++b)
									{
										if (data[b] != expect)
										{
											++failures;
											break;
										}
									}
									if (use_custom)
									{
										__perc_free(ptrs[idx]);
									}
									else
									{
										std::free(ptrs[idx]);
									}
									ptrs[idx] = ptrs.back();
									sizes[idx] = sizes.back();
									patterns[idx] = patterns.back();
									ptrs.pop_back();
									sizes.pop_back();
									patterns.pop_back();
								}
								ptrs.push_back(p);
								sizes.push_back(sz);
								patterns.push_back(pattern);
							}
							else if (op < 8)
							{
								u64 idx = rng() % ptrs.size();
								u64 new_size = size_dist(rng);
								void* p = use_custom ? __perc_realloc(ptrs[idx], new_size) : std::realloc(ptrs[idx], new_size);
								if (!p)
								{
									++failures;
									continue;
								}
								u8 pattern = (u8)((i + 17) ^ t);
								std::memset(p, pattern, new_size);
								if (use_custom && __perc_get_allocation_size(p) < new_size)
								{
									++failures;
								}
								ptrs[idx] = p;
								sizes[idx] = new_size;
								patterns[idx] = pattern;
							}
							else
							{
								u64 idx = rng() % ptrs.size();
								u8 expect = patterns[idx];
								u64 verify_size = sizes[idx];
								u8* data = (u8*)ptrs[idx];
								for (u64 b = 0; b < verify_size; ++b)
								{
									if (data[b] != expect)
									{
										++failures;
										break;
									}
								}
							}
						}

						for (u64 i = 0; i < ptrs.size(); ++i)
						{
							u8* data = (u8*)ptrs[i];
							u8 expect = patterns[i];
							u64 verify_size = sizes[i];
							for (u64 b = 0; b < verify_size; ++b)
							{
								if (data[b] != expect)
								{
									++failures;
									break;
								}
							}
							if (use_custom)
							{
								__perc_free(ptrs[i]);
							}
							else
							{
								std::free(ptrs[i]);
							}
						}
					});
			}
			for (auto& th : threads)
			{
				th.join();
			}
			auto end = std::chrono::high_resolution_clock::now();
			long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
			std::cout << label << " time(ms): " << ms << " failures: " << failures.load() << std::endl;
			return { ms, failures.load() };
		};

	auto sys_result = run_suite(false, "malloc");
	u64 total_os_usage = 0;
	u64 alloc_bytes = 0;
	u64 used_bytes = 0;
	u64 free_bytes = 0;
	u64 num_allocs = 0;
	auto custom_result = run_suite(true, "perc_alloc");
	__perc_debug_stats(total_os_usage, alloc_bytes, used_bytes, free_bytes, num_allocs);
	std::cout << "perc stats os: " << total_os_usage << " alloc: " << alloc_bytes << " used: " << used_bytes << " free: " << free_bytes << " live: " << num_allocs << std::endl;

	__perc_malloc_shutdown();
	system("pause");
	return 0;
}