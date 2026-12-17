// Автор: Котова Екатерина Антоновна
// Группа: 6105-010302D
// Задание: Вариант 25. Словом текста является последовательность букв русского алфавита длиной не более 6 символов.
//         Найти те слова, в которых буквы алфавита образуют симметричную последовательность букв(палиндром).
// Автор: Котова Екатерина Антоновна
// Группа: 6105-010302
// Дата: 04.03.26
// Задание: 
// Словом текста является последовательность букв русского алфавита длиной не более 6 символов.
// Найти те слова, в которых буквы алфавита образуют симметричную последовательность букв(палиндром).

#include <iostream>
#include <fstream>
#include <vector>
using namespace std;

// Функция проверки введенного слова на корректность
bool wordCheck(unsigned char* arr, int size)
{
    if (size == 0 || size > 6) return false;

    unsigned char* pt = arr;
    while (pt < arr + size) { // Windows-1251: А-Я = 0xC0-0xDF = 192-223, а-я = 0xE0-0xFF = 224-255, Ё=0xA8=168, ё=0xA9=184 
        //arr — указатель на первый символ слова. arr + size — указатель на элемент за последним символом. 
        // Значит, корректные адреса элементы — это[arr, arr + size)
        if (!((*pt >= 192 && *pt <= 255) || *pt == 168 || *pt == 184)) {
            return false;
        }
        pt++;
    }

    return true;
}

// Приведение букв к нижнему регистру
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

// Функция, проверяющая, является ли слово палиндромом
bool isPalindrome(unsigned char* arr, int size)
{
    int right_idx = size - 1, left_idx = 0;

    while (left_idx < right_idx) {
        if (toLower(arr[left_idx]) != toLower(arr[right_idx])) {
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
    setlocale(LC_ALL, "RU");

    ifstream ifs("input.txt");
    if (!ifs.is_open()) {
        cerr << "Error in opening input.txt. Please try again." << endl;
        return 1;
    }

    unsigned char text[1024];
    // Беззнаковый тип необходим для корректной работы с кириллицей Windows-1251 (буквы А-Я = 192-223, а-я = 224-255)
    ifs.read((char*)text, 1023);
    text[ifs.gcount()] = '\0'; // ставим завершающий ноль
    // gcount() возвращает фактическое количество прочитанных байтов
    ifs.close();

    vector<unsigned char*> result = process(text);

    ofstream ofs("output.txt");
    if (!ofs.is_open()) {
        cerr << "Error in opening/creating output.txt";
        return 1;
    }

    for (int i = 0; i < (int)result.size(); i++) {
        cout << result[i] << ' ';
        ofs << result[i] << ' ';
        delete[] result[i]; // Освобождение памяти для каждого слова-палиндрома
    }
    ofs.close();

    return 0;
}



