#include <stdio.h>

int main()
{

    char ch1{ 0 }; // (preferred)
    printf("%c", ch1); // prints character 'a'

    char ch2{ 88 }; // code point for 'b' (not preferred)
    printf("%c", ch2); // prints a character ('b')

    return 0;
}

