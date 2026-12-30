#ifndef STRING_H
#define STRING_H
#include <stdint.h>

int strings_match(const char *s1, const char *s2) {
    while (*s1 != '\0' && *s1 == *s2) {
        ++s1;
        ++s2;
    }
    return *s1 == *s2;
}

int StringPrefixMatch(const char *s, const char *prefix) {
    while (*prefix) {
        if (*s != *prefix) return 0;
        s++;
        prefix++;
    }
    return 1;
}

#define str(str1, str2, output) (output = strings_match(str1, str2))


int
strlen(const char *str) 
{
    int len = 0;
    for (len = 0; str[len] != '\0'; len++);
    return len;
}

// itoa. i steal.
void 
itoa(uint16_t num, char *str)
{
    int i = 0;

    if (num == 0) {
        str[i++] = '0';
        str[i] = '\0';
        return;
    }

    while (num > 0) {
        str[i++] = (num % 10) + '0';
        num /= 10;
    }

    str[i] = '\0';

    for (int j = 0; j < i / 2; j++) {
        char temp = str[j];
        str[j] = str[i - j - 1];
        str[i - j - 1] = temp;
    }
}

#endif /*STRING_H*/
