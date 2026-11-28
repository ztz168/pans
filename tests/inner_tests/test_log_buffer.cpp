#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include<strstream>
#include<atomic>
#include <string_view>
#include <system_error>
#include <atomic>
#include <iomanip>
#include <latch>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

#include "logger/buffer.h"
#include "logger/buffer_config.h"

//运行次数
constexpr int RUNS=7;

std::uint64_t g_target=0;
std::atomic<std::uint64_t> BENCHMARK_SINK{0};

//防止编译器优化掉
std::uint64_t Observer(std::string_view value) noexcept{
    return static_cast<std::uint64_t>(value.size())+
           static_cast<unsigned char>(value.front())+
           static_cast<unsigned char>(value[value.size()/2])+
           static_cast<unsigned char>(value.back());
}

std::uint64_t WriteWithSmallStreamBuffer(std::string_view message){
    pans::detail::InlineBuffer<pans::detail::LOG_MESSAGE_INLINE_CAPACITY> buffer;
    pans::detail::SmallStreamBuffer<pans::detail::LOG_MESSAGE_INLINE_CAPACITY> stream_buffer(buffer);

    std::ostream stream(&stream_buffer);
    stream<<message;
    return Observer(buffer.view());
};

std::uint64_t WriteWithStringStream(std::string_view message){
    std::stringstream stream;
    stream<<message;
    return Observer(stream.str());
};

template<typename Operation>
std::chrono::nanoseconds BenchmarkWrites(Operation&& operation){
    std::uint64_t checksum=0;
    const auto begin=std::chrono::steady_clock::now();
    for(std::uint64_t iter=0;iter<g_target;++iter){
        checksum+=operation();
    }
    const end=std::chrono::steady_clock::now();
    BENCHMARK_SINK.fetch_xor(checksum,std::memory_order_relaxed);
    return std::chrono::duration_cast<std::chrono::nanoseconds>(end-begin);
}

template<typename Benchmark>
double Run(Benchmark&& benchmark){
    long double total_nanoseconds=0.0L;
    for(int run=0;run<RUNS;++run){
        total_nanoseconds+=static_cast<long double> (benchmark().count());
    }
    return static_cast<double> (total_nanoseconds/RUNS);
}

void PrintResult(std::string_view name,double total_nanoseconds){
    std::cout<<std::left <<std::setw(30) <<name <<std::right
             <<total_nanoseconds<<"ns\ttotal, "
             <<total_nanoseconds/static_cast<double>(g_target)<<" ns/op \n";
}

int main(int argc,char** argv){
    if(argc <2){
        std::cerr<<"Usage: ./test_log_buffer count\n";
    }
    //默认输入正确的格式，不做校验；
    g_target=std::stoull(argv[1]);
    std::cout<<"operations: "<<g_target<<" ,average of "<< RUNS<<" runs\n\n";
    const std::array<std::size_t,6> MESSAGE_SIZES{50,100,200,500,1000,2048};
    for(const std::size_t message_size:MESSAGE_SIZES){
        const std::string message(message_size,'x');
        const double small_stream_buffer_nanosecondes=Run([&]{
            return BenchmarkWrites([&](){return WriteWithSmallStreamBuffer(message);});
        });
        const double string_stream_buffer_nanosecondes=Run([&]{
            return BenchmarkWrites([&](){return WriteWithStringStream(message);});
        });
        std::cout<<"messages: "<<message_size<<" characters"<<std::endl;
        PrintResult("SmallStreamBuffer",small_stream_buffer_nanosecondes);
        PrintResult("StringStreamBuffer",string_stream_buffer_nanosecondes);
    }
    return 0;
}