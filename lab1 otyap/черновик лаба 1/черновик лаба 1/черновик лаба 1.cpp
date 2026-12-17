#include <iostream>
#include<vector>
using namespace std;

bool wordCheck(unsigned char* arr, int size)
{
    if (size == 0 || size > 6) return false;

    unsigned char* pt = arr;
    while (pt < arr + size) {
        //arr — указатель на первый символ слова(&arr[0]).
        //    arr + size — указатель за последним символом : это то же самое, что& arr[size].
        //    Массив из size байтов занимает позиции arr[0] ... arr[size - 1].
        //    Значит, корректные адреса элементы — это[arr, arr + size) (полуинтервал, конец не включён).

        if (!((*pt >= 192 && *pt <= 255) || *pt == 168 || *pt == 184)) {
            return false;
        }
        pt++;
    }    

    return true;
}

char toLower(unsigned char idx)
{
    if (idx >= 192 && idx <= 223) { // А-Я в диапазоне 192-223
        return idx + 32;            //  + 32 для получения а-я
    }
    if (idx == 168) { // Ё
        return 184;   // ё
    }
    return idx;
}

bool isPalindrome(unsigned char* arr, int size)
{
    int right_idx = size - 1, left_idx = 0;

    while (left_idx < right_idx) {
        if (toLower(left_idx) != toLower(right_idx)) {
            return false;
        }
        else {
            left_idx++;
            right_idx--;
        }
    }

    return true;
}

vector<unsigned char*> process(unsigned char* const text)
{
    vector<unsigned char*> result;
    unsigned char word[7];
    bool skip_word = false;
    int size = 0;

    unsigned char* pt = text;
    while (*pt != '\0') {
        if (*pt == ' ' || *pt == '\t' || *pt == '\n') {
            if (!skip_word && isPalindrome(word, size) && wordCheck(word, size)) {
                word[size] = '\0';     

                unsigned char* copy = new unsigned char[size + 1];
                for (int i = 0; i <= size; i++) {
                    copy[i] = word[i];
                }
                result.push_back(copy);
            }
            size = 0;
            skip_word = false;
        }
        else if (!skip_word) {
            if (size < 6) {
                word[size++] = *pt;
            }
            else {
                skip_word = true;
                size = 0;
            }
        }
        pt++;
    }

    if (!skip_word && isPalindrome(word, size) && wordCheck(word, size)) {
        word[size] = '\0';
        unsigned char* copy = new unsigned char[size + 1];
        for (int i = 0; i <= size; i++) {
            copy[i] = word[i];
        }
        result.push_back(copy);
    }

    return result;
}

int main()
{
    std::cout << "Hello World!\n";
}

