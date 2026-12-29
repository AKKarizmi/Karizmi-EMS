// SPDX-License-Identifier: GPL-3.0-or-later
// Test-only. Both peers live in this process on loopback. No discovery or user state.
#pragma once
#include <psapi.h>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <string_view>

static double cpuSeconds() {
    FILETIME created{},exited{},kernel{},user{};
    CHECK(GetProcessTimes(GetCurrentProcess(),&created,&exited,&kernel,&user));
    auto ticks=[](FILETIME value){return (uint64_t(value.dwHighDateTime)<<32)|value.dwLowDateTime;};
    return double(ticks(kernel)+ticks(user))/1e7;
}
static int benchmarkTransports() {
    Network network;
    using Clock=std::chrono::steady_clock;
    struct Link {
        std::unique_ptr<SecureConnection> sender,reader;
        void open() {
            auto [client,server]=socketPair();
            Secret key{}; randomBytes(key);
            auto start=std::async(std::launch::async,[&]{
                return std::make_unique<SecureConnection>(std::move(server),true,key,"benchmark",now()+5000);
            });
            reader=std::make_unique<SecureConnection>(std::move(client),false,key,"benchmark",now()+5000);
            sender=start.get(); erase(key);
        }
    };
    std::cout<<"students,verified_transfers,wall_s,cpu_core_pct,working_set_mib,payload_mib_s,batch_p95_ms,new_tls_ms\n";
    for(size_t count:{1u,3u,5u,10u}) {
        std::vector<Link> links(count);
        for(auto& link:links)link.open();
        constexpr size_t rounds=40, bytes=65536;
        std::vector<uint8_t> payload(bytes),received(bytes);
        std::vector<double> latencies;
        auto start=Clock::now(); double cpu=cpuSeconds();
        for(size_t i=0;i<rounds;++i) {
            auto batch=Clock::now();
            for(size_t j=0;j<count;++j) {
                payload[0]=uint8_t(i);payload[1]=uint8_t(j);
                CHECK(links[j].sender->writeRfb(payload.data(),bytes));
            }
            for(size_t j=0;j<count;++j) {
                size_t offset=0;
                while(offset<bytes) {
                    int n=links[j].reader->readRfb(received.data()+offset,int(bytes-offset),now()+5000);
                    CHECK(n>0);offset+=n;
                }
                payload[1]=uint8_t(j);
                CHECK(received==payload);
            }
            latencies.push_back(std::chrono::duration<double,std::milli>(Clock::now()-batch).count());
        }
        const double wall=std::chrono::duration<double>(Clock::now()-start).count();
        cpu=cpuSeconds()-cpu;
        PROCESS_MEMORY_COUNTERS memory{};
        CHECK(GetProcessMemoryInfo(GetCurrentProcess(),&memory,sizeof(memory)));
        std::sort(latencies.begin(),latencies.end());
        links.front().sender->stop();
        links.front().reader->stop();
        const auto reset=Clock::now();
        links.front().open();
        const auto elapsed=std::chrono::duration<double,std::milli>(Clock::now()-reset).count();
        for(auto& link:links)CHECK(link.sender->alive() && link.reader->alive());
        std::cout<<std::fixed<<std::setprecision(3)<<count<<','<<rounds*count<<','<<wall<<','
                 <<100*cpu/wall<<','<<memory.WorkingSetSize/1048576.0<<','<<bytes*rounds*count/1048576.0/wall
                 <<','<<latencies[rounds*95/100-1]<<','<<elapsed<<'\n';
    }
    return 0;
}
