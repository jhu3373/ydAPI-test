#include <cstddef>  // for std::size_t
#include <iostream>

#include <iostream>
#include <limits>

int main()
{

    char ch1{ 0 }; // (preferred)
    std::cout << ch1; // cout prints character 'a'

    char ch2{ 88 }; // code point for 'b' (not preferred)
    std::cout << ch2; // cout prints a character ('b')


    return 0;
}