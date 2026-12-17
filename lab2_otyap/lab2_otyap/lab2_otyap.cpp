// Автор: Котова Екатерина Антоновна
// Группа: 6105-010302D
// Вариант: 25
// Задание: Словом текста является последовательность букв русского алфавита длиной не более 6 символов.
//          Найти те слова, в которых буквы алфавита образуют симметричную последовательность букв(палиндром)

#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <vector>
using namespace std;

// Максимальная длина слова, которое программа считает допустимым
const int MAX_WORD_LEN = 6; 
// Размер алфавита: 33 буквы русского алфавита
const int ALPHABET_SIZE = 33;
// Максимальное число состояний в автомате (возникает в случае, если все 6 букв оказались различны)
const int MAX_STATES = 7;
// Значение, соответствующее отсутствию перехода
const int NO_TRANSITION = -1;

// Матрица переходов автомата
// matrix[state][charIndex] = номер следующего состояния
int matrix[ALPHABET_SIZE][MAX_STATES];
// Количество уже созданных состояний
int stateCount;

// Контейнер лексемы
struct Lex {
    // Флаг корректности лексемы, принимает значение true, если лексема - палиндром
    bool valid;     
    char* str;  // Текст лексемы
};

// Функция: charToIndex
// Цель: Преобразовать байт символа из кодировки Windows-1251
//       в индекс буквы русского алфавита для работы с массивом переходов
// Параметры:
//          - c(unsigned char): байт символа из строки
// Возвращает:
//          - индекс(int), если символ является русской буквой
//          - -1, если символ не входит в русский алфавит
int charToIndex(unsigned char c) {
    if (c >= 224 && c <= 255) return c - 224;   // Строчные буквы а..я
    if (c >= 192 && c <= 223) return c - 192;   // Заглавные буквы А..Я
    if (c == 184) return 32;                    // Ё
    if (c == 168) return 32;                    // ё
    return -1;
}

// Функция: isDelimiter
// Цель: Определить, является ли символ разделителем
// Параметры:
//          - c(unsigned char): проверяемый символ
// Возвращает:
//          - true(bool), если символ является пробелом, табуляцией, переводом строки или символом конца строки
//          - false(bool), если символ не является разделителем
bool isDelimiter(unsigned char c) {
    return (c == ' ' || c == '\t' || c == '\n' || c == '\0');
}

// Функция: initMatrix
// Цель: Инициализировать матрицу переходов автомата значением NO_TRANSITION
//        и сбросить количество состояний
// Параметры: отсутствуют
// Возвращает: ничего(void)
void initMatrix() {
    // Проход по всем символам алфавита
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        // Проход по всем состояниям автомата
        for (int j = 0; j < MAX_STATES; j++) {
            // Установка отсутствия перехода
            matrix[i][j] = NO_TRANSITION;
        }
    }
    stateCount = 1;
}

// Функция: isPalindrome
// Цель: Проверить, является ли слово палиндромом, обрабатывая строку слева направо
//       и используя конечный автомат для запоминания переходов между состояниями.
// Параметры:
//          - wordStart(unsigned char*): указатель на начало слова, которое нужно проверить
//          - outLen(int*): указатель на переменную, куда будет записана длина слова
// Возвращает:
//          - true(bool), если слово считается палиндромом
//          - false(bool), если слово не является палиндромом, слишком длинное,
//            содержит недопустимый символ или автомат не может продолжить работу
bool isPalindrome(unsigned char* word, int* length) {
    // Инициализируем матрицу переходов перед обработкой нового слова,
    // чтобы автомат начинал работу с чистого состояния
    initMatrix();

    int cur_state = 0;   // Номер текущего состояния автомата
    int word_len = 0;    // Количество уже просмотренных символов текущего слова
    unsigned char* ptr = word;     // Указатель на текущий символ слова
    int char_idx;

    // Пока текущий символ не является разделителем, продолжаем анализ слова
    while (!isDelimiter(*ptr)) {
        // Проверка границ массива для cur_state
        if (cur_state < 0 || cur_state >= MAX_STATES) {
            // Если состояние стало недопустимым, всё равно дочитываем оставшиеся символы
            // до разделителя, чтобы корректно определить длину слова
            while (!isDelimiter(*ptr)) {
                ptr++;
            }
            *length = ptr - word; // Записываем длину слова
            return false;
        }
        // Текущий символ входит в состав слова, значит увеличиваем длину
        word_len++;
        if (word_len > MAX_WORD_LEN) {
            while (!isDelimiter(*ptr)) {
                ptr++;
            }
            *length = ptr - word;
            return false;
        }
        // Преобразование текущего символа в индекс русского алфавита
        char_idx = charToIndex(*ptr);
        if (char_idx == -1) {
            while (!isDelimiter(*ptr)) {
                ptr++;
            }
            *length = ptr - word;
            return false;
        }
        // Переход из текущего состояния по символу char_idx
        int next_state = matrix[char_idx][cur_state];
        // Если переход уже существует, то переходим в соответствующее состояние
        if (next_state != NO_TRANSITION) cur_state = next_state;
        else {
            if (stateCount == 1) {
                matrix[char_idx][cur_state] = cur_state;
                cur_state = matrix[char_idx][cur_state];
            }
            else if (cur_state > 0 && matrix[char_idx][cur_state - 1] != NO_TRANSITION) {
                // Наследуем переход предыдущего состояния
                matrix[char_idx][cur_state] = matrix[char_idx][cur_state - 1];
                cur_state = matrix[char_idx][cur_state];
            }
            else { // Создаём новое состояние только если нет наследования
                if (stateCount >= MAX_STATES) {
                    *length = word_len;
                    return false;
                }
                // Создаем новое состояние, увеличиваем счетчик состояний
                int new_state = stateCount++;
                // Записываем переход из текущего состояния в новое по текущему символу
                matrix[char_idx][cur_state] = new_state;
                // Записываем симметричный переход обратно в текущее состояние
                matrix[char_idx][new_state] = cur_state;

                // После создания нового состояния делаем его текущим
                cur_state = new_state;
            }
        }
        ptr++;  // Переход к следующему символу слова
    }
    *length = word_len;

    if (!cur_state) {
        if (matrix[char_idx][stateCount] == matrix[char_idx][stateCount - 1]) {
            return false;
        }
    }
    // Если конечное состояние 0, то слово является палиндромом
    return !cur_state;
}


// Функция: LexAnalysis
// Цель: Разобрать входную строку на слова (лексемы), проверить каждое слово на палиндромность
//       и вернуть вектор только с палиндромными словами
// Параметры:
//          - str(unsigned char*): указатель на входную строку с текстом
// Возвращает:
//          - vector<Lex>: вектор структур Lex, содержащий только слова-палиндромы
void LexAnalysis(unsigned char* str, vector<Lex>& result) {
    unsigned char* ptr = str;

    while (*ptr) {
        // Внутренний цикл пропуска всех разделителей
        while (*ptr && isDelimiter(*ptr)) {
            ptr++;
        }
        // Если после пропуска разделителей дошли до конца строки, выходим из цикла
        if (!*ptr) break;
        // Запоминаем начало найденного слова
        unsigned char* word = ptr;
        int word_len = 0;
        bool isPal = isPalindrome(word, &word_len);

        // Создаём новую структуру Lex для текущего слова
        Lex lexema;
        lexema.str = new char[word_len + 1];

        // src - оригинальное слово в str
        unsigned char* src = word;
        // dst — новая копия слова в lexema.str
        char* dst = lexema.str;
        for (int i = 0; i < word_len; i++) {
            *dst++ = static_cast<char>(*src++);
        }
        *dst = '\0';

        if (isPal) {
            lexema.valid = true;
            result.push_back(lexema);
        }
        // Переход к позиции сразу после текущего слова
        ptr = word + word_len;
    }
}

// Функция: readFromFile
// Цель: Прочитать данные файла в динамическ массив unsigned char
// Параметры:
//          - filename(const char*): имя входного файла
// Возвращает:
//          - указатель на массив байтов файла + '\0' (unsigned char*)
//          - nullptr при ошибке открытия файла
unsigned char* readFromFile(const char* filename) {
    ifstream fin(filename);
    if (!fin.is_open()) {
        return nullptr;
        cout << "Error in opening input.txt";
    }
    // Определение длины строки
    int size = 0;
    char ch;
    while (fin.get(ch)) {
        size++;
    }

    // Метод сбрасывает все флаги ошибок потока, возвращая его в работоспособное состояние после неудачной операции ввода
    fin.clear();
    // Метод перемещает указатель чтения в объекте fin на позицию 0 байт от начала файла,
    // то есть возвращает его в самое начало для повторного чтения содержимого.
    fin.seekg(0);

    unsigned char* input_str = new unsigned char[size + 1];
    int i = 0;
    // Чтение данных из файла в выделенную память
    while (fin.get(ch) && i < size) {
        input_str[i++] = static_cast<unsigned char>(ch);
    }
    input_str[size] = '\0';
    fin.close();
    return input_str;
}

// Функция: writeResult
// Цель: Записать в файл и вывести на экран только слова-палиндромы из вектора лексем
// Параметры:
//          - filename(const char*): имя выходного файла
//          - lexemes(vector<Lex>&): ссылка на вектор лексем для вывода
// Возвращает: ничего (void)
void writeResult(const char* filename, vector<Lex>& lexemes) {
    ofstream fout(filename);
    cout << lexemes[0].str;
    fout << lexemes[0].str;
    for (size_t i = 1; i < lexemes.size(); i++) {
            cout << " " << lexemes[i].str;
            fout << " " << lexemes[i].str;
    }
    fout.close();
}

int main() {
    setlocale(LC_ALL, "Ru");

    unsigned char* str = readFromFile("input.txt");
    if (!str) return 1;

    vector<Lex> result;
    LexAnalysis(str, result);
    writeResult("output.txt", result);

    delete[] str;
    for (size_t i = 0; i < result.size(); i++) {
        delete[] result[i].str;
    }

    return 0;
}