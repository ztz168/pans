#include "printHelloWorld.h"
#include <iostream>
#include <source_location>

void printHelloWorld() {
    const std::source_location& location=std::source_location::current();
    std::cout<<"line: "<<location.line() << " Hello, World! "<<"function name: "<<location.function_name() << std::endl;
}