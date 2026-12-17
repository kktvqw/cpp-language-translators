// Автор: Котова Екатерина Антоновна
// Группа: 6105-010302D

#include <iostream>
#include <fstream>
#include <vector>
#include <cstdlib>
#include <cstring>
using namespace std;

const int MaxConst = 32767;
const int MaxSize = 5;

enum LexType { kw, id, vl, co, ao, eq, sc, wl };
// kw - ключевое слово
// id - идентификатор
// vl - целочисленная константа
// co - операция сравнения
// ao - арифметическая операция
// eq - операция присваивания
// sc - разделитель операторов (точка с запятой)
// wl - ошибочная лексема

// Сигналы, соответствующие категориям входных символов
enum Signal { Letter, Digit, Separator, Less, Greater, Equal, Arithm, Semicolon, End, Other };

enum State { S, Ai, Ac, As, Bs, Cs, Ds, E, F };
// S  - начальное состояние, состояние после разделителя
// Ai - формирование идентификатора или ключевого слова
// Ac - формирование целочисленной константы
// As - принят символ '<'
// Bs - принят символ '>'
// Cs - принята арифметическая операция
// Ds - принят символ, завершающий лексему ('=', ';') 
//      или второй символ двухсимвольной лексемы сравнения '<>'
// E  - состояние ошибки
// F  - финальное состояние

const int SignalCount = 10;     // Количество сигналов 
const int StateCount = 9;       // Количество состояний
State table[SignalCount][StateCount];

// Лексема
struct Lex {
    LexType type;   // Тип лексемы
    char* text;     // Текст лексемы
};

// Функция классифицирует символ с по категориям алфавита автомата
Signal getSignal(char c) {
    if (c == '\0') return End;
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r') return Separator;
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) return Letter;
    if (c >= '0' && c <= '9') return Digit;
    if (c == '<') return Less;
    if (c == '>') return Greater;
    if (c == '=') return Equal;
    if (c == '+' || c == '-' || c == '*' || c == '/') return Arithm;
    if (c == ';') return Semicolon;
    return Other;
}

// Функция, реализующая заполнение таблицы переходов конечного автомата
void fillTable(State t[SignalCount][StateCount]) {
    // Переходы из любого рабочего состояния определяются текущим сигналом
    for (int st = 0; st < E; ++st) {
        t[Separator][st] = S;
        t[Letter][st] = Ai;
        t[Digit][st] = Ac;
        t[Less][st] = As;
        t[Greater][st] = Bs;
        t[Equal][st] = Ds;
        t[Arithm][st] = Cs;
        t[Semicolon][st] = Ds;
        t[End][st] = F;
        t[Other][st] = E;
    }
    // Отдельное заполнение таблицы для случаев, зависящих от сигнала и состояния
    t[Letter][Ac] = E;   // Недопустимо появление буквы после константы
    t[Digit][Ai] = Ai;   // Допустимо появление цифры в составе идентификатора
    t[Less][As] = E;     // Недопустимо повторное появление символа '<' после '<'
    t[Greater][As] = Ds; // Принят второй символ двухсимвольной лексемы сравнения '<>'
    t[Greater][Bs] = E;  // Недопустимо повторное появление символа '>' после '>'
    t[Equal][As] = Ds;   // '<' уже завершено как co, '=' начнёт новую лексему eq
    t[Equal][Bs] = Ds;   // '>' уже завершено как co, '=' начнёт новую лексему eq
    t[Equal][Ds] = E;    // Недопустимо появление символа '=' после завершённой лексемы
}

//Функция, реализующая классификацию и добавление лексемы в итоговый список
void addLex(char* start, char* end, vector<Lex>& result) {
    // start - указатель на первый символ лексемы во входной строке
    // end - указатель на символ, следующий за последним символом лексемы
    int len = end - start;
    char* str = new char[len + 1];
    memcpy(str, start, len);
    str[len] = '\0';
    LexType type;

    // Арифметические операции
    if (len == 1 && (*str == '+' || *str == '-' || *str == '*' || *str == '/')) type = ao;
    // Односимвольные операции сравнения '<' и '>'
    else if (len == 1 && (*str == '<' || *str == '>')) type = co;
    // Двухсимвольная операция сравнения '<>'
    else if (len == 2 && *str == '<' && *(str + 1) == '>') type = co;
    // Операция присваивания
    else if (len == 1 && *str == '=') type = eq;
    // Разделитель ;
    else if (len == 1 && *str == ';') type = sc;
    // Идентификатор или ключевое слово
    else if ((*str >= 'A' && *str <= 'Z') || (*str >= 'a' && *str <= 'z')) {
        const char* keywords[] = { "select", "case", "default", "end", "and", "or", "not" };
        type = id;
        for (size_t k = 0; k < sizeof(keywords) / sizeof(*keywords); ++k) {
            if (strcmp(str, keywords[k]) == 0) {
                type = kw;
                break;
            }
        }
        if (type == id && len > MaxSize) type = wl;
    }
    // Целочисленная константа
    else if (*str >= '0' && *str <= '9') {
        // Проверка диапазона
        if (len <= MaxSize) {
            int v = atoi(str);
            type = (v > MaxConst) ? wl : vl;
        }
        else type = wl;
    }
    // Все остальные случаи классифицируются как ошибочная лексема
    else type = wl;

    Lex lex;
    lex.text = str;
    lex.type = type;
    result.push_back(lex);
}

// Функция, проверяющая, является ли текущее состояние накапливающим лексему
bool isWorking(State s) {
    return s >= Ai && s <= Ds;
}

// Функция, проверяющая, является ли переход продолжением двухсимвольной лексемы сравнения '<>' (As->Ds)
bool isContinuing(State state, State new_state, char c) {
    return state == As && new_state == Ds && c == '>';
}

// Функция, определяющая, закончилась ли на текущем шаге автомата одна лексема
bool isEnd(State state, State new_state, char c) {
    if (isContinuing(state, new_state, c)) return false;
    // Если состояние изменилось, то дошли до границы лексемы
    if (state != new_state) return true;
    // Если два односимвольных знака идут подряд (например, ";;"),
    // то они должны быть разделены на две отдельные лексемы
    if (state == Ds && new_state == Ds) return true;
    if (state == Cs && new_state == Cs) return true;
    return false;
}

// Функция, обрабатывающая состояние ошибки. Вызывается, когда автомат столкнулся с недопустимым переходом
// Накапливаем все символы до разделителя и формируем единую ошибочную лексему типа wl
void processError(char*& str, char*& lex_start, State state, vector<Lex>& result) {
    // Если на момент возникновения ошибки уже была накоплена завершённая односимвольная лексема,
    // то её нужно сначала корректно добавить, а ошибочную лексему начать с текущего символа
    if (state == Ds) {
        addLex(lex_start, str, result);
        lex_start = str;
    }
    // Если на момент возникновения ошибки лексема ещё не начала накапливаться,
    // то началом ошибочной лексемы считаем текущий символ
    if (!isWorking(state)) lex_start = str;
    if (*str) ++str; // Включаем первый ошибочный символ в лексему
    while (*str) { // Дочитываем ошибочную лексему 
        Signal s = getSignal(*str);
        // Разделителями ошибочной лексемы считаем не только стандартные разделители,
        // но и знаки сравнения, арифметические операции, точку с запятой
        if (s >= Separator && s <= End) break;
        ++str;
    }
    // Формируем ошибочную лексему и записываем ее в контейнер
    Lex lex;
    int len = str - lex_start;
    lex.text = new char[len + 1];
    memcpy(lex.text, lex_start, len);
    lex.text[len] = '\0';
    lex.type = wl;
    result.push_back(lex);
}

// Функция, реализующая лексический анализ входной строки str
void lexAnalysis(char* str, vector<Lex>& result) {
    fillTable(table);   // Инициализация таблицы переходов
    State state = S;    // Текущее состояние автомата, изначально — начальное
    char* lex_start = str;  // Указатель на начало текущей накапливаемой лексемы
    State new_state = table[getSignal(*str)][state];

    while (new_state != F) {
        // Обработка состояния ошибки
        if (new_state == E) {
            processError(str, lex_start, state, result);
            // После вызова processError состояние сбрасывается в S
            // Анализ продолжается с того символа, на который теперь указывает str
            state = S;
            new_state = table[getSignal(*str)][state];
            continue;
        }

        if (isEnd(state, new_state, *str)) {
            // Если предыдущее состояние было рабочим (Ai...Ds), значит в нём накапливалась лексема, передаем в addLex
            if (isWorking(state)) addLex(lex_start, str, result);
            // Если новое состояние тоже рабочее, значит начинается новая лексема. Фиксируем её начало на текущем символе
            if (isWorking(new_state)) lex_start = str;
        }
        state = new_state;
        ++str;
        new_state = table[getSignal(*str)][state];
    }
    // Если на момент достижения конца строки автомат находился в рабочем состоянии,
    // значит накапливалась лексема, которую нужно завершить и добавить в список
    if (isWorking(state)) addLex(lex_start, str, result);
}

// Функция чтения содержимого файла filename
char* readFromFile(const char* filename) {
    // Открытие файла в бинарном режиме
    ifstream fin(filename, ios::binary);
    if (!fin.is_open()) {
        cout << "Error in opening " << filename << endl;
        return nullptr;
    }

    // Перемещаем указатель чтения в конец файла
    fin.seekg(0, ios::end);
    // Получаем позицию, равную размеру файла в байтах
    streamsize size = fin.tellg();
    // Возвращаем указатель в начало файла
    fin.seekg(0, ios::beg);

    // Записываем строку известного размера в массив input_str 
    char* input_str = new char[size + 1];
    if (size > 0) fin.read(input_str, size);
    input_str[size] = '\0';

    fin.close();
    return input_str;
}

// Функция преобразования значения типа LexType в текстовое представление
const char* typeToStr(LexType t) {
    if (t == kw) return "kw";
    else if (t == id) return "id";
    else if (t == vl) return "vl";
    else if (t == co) return "co";
    else if (t == ao) return "ao";
    else if (t == eq) return "eq";
    else if (t == sc) return "sc";
    else if (t == wl) return "wl";
    else return "error"; // Непредусмотренное значение
}

// Функция вывода всех лексем заданного типа type, разделенных пробелами
void printLine(ofstream& fout, const vector<Lex>& lexemes, LexType type) {
    size_t i = 0;
    // Поиск первой лексемы нужного типа в векторе
    while (i < lexemes.size() && lexemes[i].type != type) ++i;

    if (i < lexemes.size()) {
        // Первую найденную лексему выводим без пробела перед ней
        fout << lexemes[i].text;
        cout << lexemes[i].text;
        // Все последующие лексемы того же типа выводим с предшествующим пробелом
        for (size_t j = i + 1; j < lexemes.size(); ++j) {
            if (lexemes[j].type == type) {
                fout << ' ' << lexemes[j].text;
                cout << ' ' << lexemes[j].text;
            }
        }
    }
}

// Функция вывода итогового результата
void writeResult(const char* filename, const vector<Lex>& lexemes) {
    ofstream fout(filename);
    if (!fout.is_open()) {
        cout << "Error in opening " << filename << endl;
        return;
    }
    // Первая строка: все лексемы с указанием их типов
    if (!lexemes.empty()) {
        fout << lexemes[0].text << '[' << typeToStr(lexemes[0].type) << ']';
        cout << lexemes[0].text << '[' << typeToStr(lexemes[0].type) << ']';
    }
    for (size_t i = 1; i < lexemes.size(); ++i) {
        fout << ' ' << lexemes[i].text << '[' << typeToStr(lexemes[i].type) << ']';
        cout << ' ' << lexemes[i].text << '[' << typeToStr(lexemes[i].type) << ']';
    }
    fout << endl;
    cout << endl;

    // Вторая строка: список всех идентификаторов
    printLine(fout, lexemes, id);
    fout << endl;
    cout << endl;
    // Третья строка: список всех целочисленных констант
    printLine(fout, lexemes, vl);

    fout.close();
}

int main() {
    // Чтение входного текста из файла input.txt
    char* str = readFromFile("input.txt");
    if (!str) return 1;

    vector<Lex> result; // Вектор для хранения результата лексического анализа
    // Запуск лексического анализа
    lexAnalysis(str, result);
    // Запись результата в выходной файл
    writeResult("output.txt", result);

    // Освобождение динамически выделенной памяти под входную строку
    delete[] str;
    // Освобождение памяти под текст каждой лексемы
    for (size_t i = 0; i < result.size(); ++i) delete[] result[i].text;

    return 0;
}
