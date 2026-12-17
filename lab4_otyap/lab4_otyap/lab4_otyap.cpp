// Автор: Котова Екатерина Антоновна
// Группа: 6105-010302D
#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <vector>
#include <cstdlib>
#include <cstring>
using namespace std;

const int MaxSize = 5; // Максимальная длина идентификатора
const int MaxConst = 32767;
const int MinConst = -32768;

// Типы лексем
enum LexType { se, ca, de, en, eq, id, vl, ao, wl };
const int LexTypeCount = 9;

// Лексема
struct Lex {
    LexType type;   // Тип лексемы
    char* text;     // Текст лексемы
};

// Сигналы, соответствующие категориям входных символов
enum Signal { Letter, Digit, Separator, Equal, Arithm, End, Other };
const int SignalCount = 7;

// Состояния автомата лексического анализатора
enum LexState { LS, LAi, LAc, LCs, LDs, LE, LF };
// LS - начальное состояние
// LAi - накапливается идентификатор или ключевое слово
// LAc - накапливается целочисленная константа
// LCs - принята арифметическая операция
// LDs - принят символ '='
// LE - состояние ошибки
// LF - конечное состояние
const int LexStateCount = 7;

// Матрица переходов автомата лексического анализатора
const LexState lex_table[SignalCount][LexStateCount] = {
    // Текущее состояние:   LS    LAi   LAc   LCs   LDs   LE    LF
    /* Letter    */       { LAi,  LAi,  LE,   LAi,  LAi,  LE,   LAi  },
    /* Digit     */       { LAc,  LAi,  LAc,  LAc,  LAc,  LE,   LAc  },
    /* Separator */       { LS,   LS,   LS,   LS,   LS,   LE,   LS   },
    /* Equal     */       { LDs,  LDs,  LDs,  LDs,  LDs,  LE,   LDs  },
    /* Arithm    */       { LCs,  LCs,  LCs,  LCs,  LCs,  LE,   LCs  },
    /* End       */       { LF,   LF,   LF,   LF,   LF,   LF,   LF   },
    /* Other     */       { LE,   LE,   LE,   LE,   LE,   LE,   LE   }
};

// Состояния автомата синтаксического анализатора
enum SynState { N = -1, S, Q1, Q2, Q3, Q4, Q5, Q6, Q7, Q3b, Q4b, Q5b, Q6b, Q7b, Q8, Q9, Q10, Q11, F };
// S - начальное состояние
// Q1 - операнд арифм.выражения после select (ожидает id, vl)
// Q2 - после операнда: продолжение или начало case (ожидает ao, ca)
// Q3 - константа после case (ожидает vl)
// Q4 - идентификатор оператора в case-блоке (ожидает id)
// Q5 - знак = в case-операторе (ожидает eq)
// Q6 - операнд правой части в case-операторе (ожидает id, vl)
// Q7 - после операнда: продолжение/новый case/default/end
// Q3b - константа во второй case-ветке (ожидает vl)
// Q4b - идентификатор оператора во второй case-ветке (ожидает id)
// Q5b - знак = в операторе второй case-ветки (ожидает eq)
// Q6b - операнд правой части в операторе второй case-ветки (ожидает id, vl)
// Q7b - после операнда второй case-ветки:  (ожидает ao/de/en)
// Q8 - идентификатор оператора в default-блоке (ожидает id)
// Q9 - знак = в default-операторе (ожидает eq)
// Q10 - операнд правой части в default-операторе (ожидает id, vl)
// Q11 - после операнда: продолжение или end (ожидает ao, en)
// F - конечное состояние (одна конструкция полностью прочитана)
// N - отсутствие перехода
const int SynStateCount = 18;

// Матрица переходов автомата синтаксического анализатора
const SynState syn_table[LexTypeCount][SynStateCount] = {
    // Состояние:   S    Q1   Q2   Q3   Q4   Q5   Q6   Q7   Q3b  Q4b  Q5b  Q6b  Q7b  Q8   Q9   Q10  Q11  F
    /* se */     {  Q1,  N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N  },
    /* ca */     {  N,   N,   Q3,  N,   N,   N,   N,   Q3b, N,   N,   N,   N,   N,   N,   N,   N,   N,   N  },
    /* de */     {  N,   N,   N,   N,   N,   N,   N,   Q8,  N,   N,   N,   N,   Q8,  N,   N,   N,   N,   N  },
    /* en */     {  N,   N,   N,   N,   N,   N,   N,   F,   N,   N,   N,   N,   F,   N,   N,   N,   F,   N  },
    /* eq */     {  N,   N,   N,   N,   N,   Q6,  N,   N,   N,   N,   Q6b, N,   N,   N,   Q10, N,   N,   N  },
    /* id */     {  N,   Q2,  N,   N,   Q5,  N,   Q7,  N,   N,   Q5b, N,   Q7b, N,   Q9,  N,   Q11, N,   N  },
    /* vl */     {  N,   Q2,  N,   Q4,  N,   N,   Q7,  N,   Q4b, N,   N,   Q7b, N,   N,   N,   Q11, N,   N  },
    /* ao */     {  N,   N,   Q1,  N,   N,   N,   N,   Q6,  N,   N,   N,   N,   Q6b, N,   N,   N,   Q10, N  },
    /* wl */     {  N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N,   N  }
};

// Функция классифицирует символ 'с' по категориям алфавита автомата
Signal getSignal(char c) {
    if (c == '\0') return End;
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r') return Separator;
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) return Letter;
    if (c >= '0' && c <= '9') return Digit;
    if (c == '=') return Equal;
    if (c == '+' || c == '-') return Arithm;
    return Other;
}

// Функция преобразования значения типа LexType в текстовое представление
const char* typeToStr(LexType t) {
    if (t == se) return "se";
    else if (t == ca) return "ca";
    else if (t == de) return "de";
    else if (t == en) return "en";
    else if (t == eq) return "eq";
    else if (t == id) return "id";
    else if (t == vl) return "vl";
    else if (t == ao) return "ao";
    else if (t == wl) return "wl";
    else return "error";  // Непредусмотренное значение
}

// Функция, определяющая является ли последняя добавленная лексема унарным минусом перед константой
// Возвращает true, если унарным, и false, если бинарным (или если минуса вообще нет)
bool checkMinus(vector<Lex>& result) {
    // Если в списке вообще нет лексем, то и склеивать не с чем
    if (result.empty()) return false;

    Lex& last = result.back(); // back() возвращает ссылку на последний элемент вектора

    // Тип последней лексемы должен быть ao (арифметическая операция)
    // Текст лексемы должен быть строго '-'
    if (last.type != ao || last.text[0] != '-') return false;

    // Если '-' является единственной лексемой во всём списке (size == 1),
    // то перед ним ничего нет - значит он стоит в самом начале выражения
    // и однозначно унарный.
    if (result.size() == 1) return true;

    // result.size()-1 это индекс последнего элемента (самого минуса),
    // result.size()-2 это индекс лексемы перед минусом
    LexType prev = result[result.size() - 2].type;

    // Минус считается унарным, только если перед ним стоит не операнд.
    // Операнд - это идентификатор (id) или константа (vl).
    // Если перед '-' стоит id или vl: это бинарное вычитание
    // Иначе: это унарный знак константы, возвращаем true - склеиваем
    return (prev != id && prev != vl);
}

// Функция, реализующая классификацию и добавление лексемы в итоговый список
void addLex(char* start, char* end, vector<Lex>& result) {
    // start - указатель на первый символ лексемы во входной строке
    // end - указатель на символ, следующий за последним символом лексемы
    int len = static_cast<int>(end - start);
    char* str = new char[len + 1];
    memcpy(str, start, len);
    str[len] = '\0';
    LexType type;

    // Арифметические операции
    if (len == 1 && (*str == '+' || *str == '-')) type = ao;
    // Операция присваивания
    else if (len == 1 && *str == '=') type = eq;
    // Идентификатор или ключевое слово
    else if ((*str >= 'A' && *str <= 'Z') || (*str >= 'a' && *str <= 'z')) {
        if (!strcmp(str, "select")) type = se;
        else if (!strcmp(str, "case")) type = ca;
        else if (!strcmp(str, "default")) type = de;
        else if (!strcmp(str, "end")) type = en;
        else if (len > MaxSize) type = wl;
        else type = id;
    }
    // Целочисленная константа
    else if (*str >= '0' && *str <= '9') {
        // Проверка отрицательной целочисленной константы
        if (checkMinus(result)) {
            char* merged_val = new char[len + 2]; // выделяем на минус+длина+завершающий ноль
            merged_val[0] = '-'; // самый первый символ новой строки
            memcpy(merged_val + 1, str, len); // копируем число, записываем с позиции 1
            merged_val[len + 1] = '\0'; //ставим завершающий ноль

            if (len <= MaxSize) { // учитываем именно сколько цифр, без минуса
                int v = atoi(merged_val);
                if (v >= MinConst) {
                    delete[] result.back().text; // освобождаем память, выделенную в поле структуры
                    result.pop_back(); // удаляем минус
                    delete[] str; //освобождаем строку без минуса
                    str = merged_val;
                    type = vl;
                }
                else {
                    delete[] merged_val;
                    type = wl;
                }
            }
            else {
                delete[] merged_val;
                type = wl;
            }
        }
        // Проверка положительной целочисленной константы
        else {
            if (len <= MaxSize) {
                int v = atoi(str);
                type = (v > MaxConst) ? wl : vl;
            }
            else type = wl;
        }
    }
    // Все остальные случаи классифицируются как ошибочная лексема
    else type = wl;

    Lex lex;
    lex.text = str;
    lex.type = type;
    result.push_back(lex);
}

// Функция, проверяющая, является ли текущее состояние накапливающим лексему
bool isWorking(LexState s) {
    return s >= LAi && s <= LDs;
}

// Функция, определяющая, закончилась ли на текущем шаге автомата одна лексема
bool isEnd(LexState state, LexState new_state) {
    // Любая смена состояния = граница лексемы
    if (state != new_state) return true;
    // Если два односимвольных знака идут подряд,
    // то они должны быть разделены на две отдельные лексемы
    if (state == LDs && new_state == LDs) return true;
    if (state == LCs && new_state == LCs) return true;
    return false;
}

// Функция, обрабатывающая состояние ошибки. Вызывается, когда автомат столкнулся с недопустимым переходом.
// Накапливаем все символы до разделителя и формируем единую ошибочную лексему типа wl
void processError(char*& str, char*& lex_start, LexState state, vector<Lex>& result) {
    // Если на момент возникновения ошибки уже была накоплена завершённая односимвольная лексема,
    // то её нужно сначала корректно добавить, а ошибочную лексему начать с текущего символа
    if (state == LDs) {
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
        if (s == Separator || s == End || s == Equal || s == Arithm) break;
        ++str;
    }
    // Формируем ошибочную лексему и записываем ее в контейнер
    Lex lex;
    int len = static_cast<int>(str - lex_start); // ptrdiff_t
    lex.text = new char[len + 1];
    memcpy(lex.text, lex_start, len);
    lex.text[len] = '\0';
    lex.type = wl;
    result.push_back(lex);
}

// Функция, реализующая лексический анализ входной строки str
void lexAnalysis(char* str, vector<Lex>& result) {
    LexState state = LS;    // Текущее состояние автомата, изначально — начальное
    char* lex_start = str;  // Указатель на начало текущей накапливаемой лексемы
    LexState new_state = lex_table[getSignal(*str)][state];

    while (new_state != LF) {
        // Обработка состояния ошибки
        if (new_state == LE) {
            processError(str, lex_start, state, result);
            // После вызова processError состояние сбрасывается в S
            // Анализ продолжается с того символа, на который теперь указывает str
            state = LS;
            new_state = lex_table[getSignal(*str)][state];
            continue;
        }

        if (isEnd(state, new_state)) {
            // Если предыдущее состояние было рабочим (Ai...Ds), значит в нём накапливалась лексема, передаем в addLex
            if (isWorking(state)) addLex(lex_start, str, result);
            // Если новое состояние тоже рабочее, значит начинается новая лексема. Фиксируем её начало на текущем символе
            if (isWorking(new_state)) lex_start = str;
        }
        state = new_state;
        ++str;
        new_state = lex_table[getSignal(*str)][state];
    }
    // Если на момент достижения конца строки автомат находился в рабочем состоянии,
    // значит накапливалась лексема, которую нужно завершить и добавить в список
    if (isWorking(state)) addLex(lex_start, str, result);
}

bool syntaxAnalysis(vector<Lex>& lex, int& pos, SynState& state) {
    state = S;
    for (size_t i = 0; i < lex.size(); ++i) {
        // Если предыдущая конструкция завершена, начинаем новую
        if (state == F) state = S; // ОБРАБОТКА НЕСКОЛЬКИХ КОНСТРУКЦИЙ ПОДРЯД
        SynState next = syn_table[lex[i].type][state]; 
        if (next == N) { // ОБНАРУЖЕНИЕ СИНТАКСИЧЕСКОЙ ОШИБКИ
            pos = i;
            return false;
        }
        state = next;
    }
    // После обработки всех лексем мы должны находиться в принимающем состоянии
    if (state != F) { 
        pos = lex.size();
        return false;
    }
    return true;
}

// Запись отсортированного по алфавиту списка ожидаемых типов лексем
// для указанного состояния автомата синтаксического анализа
void writeExpected(ofstream& fout, SynState state) {
    // Собираем типы лексем, для которых из state есть переход
    LexType expected[LexTypeCount];
    int cnt = 0;

    for (int t = 0; t < LexTypeCount; ++t) {
        if (syn_table[t][state] != N) expected[cnt++] = static_cast<LexType>(t);
    }

    // Сортируем пузырьком по лексикографическому порядку строковых имён
    for (int i = 0; i < cnt - 1; ++i) {
        for (int j = 0; j < cnt - 1 - i; ++j) {
            if (strcmp(typeToStr(expected[j]), typeToStr(expected[j + 1])) > 0) {
                LexType temp = expected[j];
                expected[j] = expected[j + 1];
                expected[j + 1] = temp;
            }
        }
    }
    // Список выводится в лексикографическом порядке имён типов лексем   
    for (int i = 0; i < cnt; ++i) {
        if (i > 0) fout << ' ';
        fout << typeToStr(expected[i]);
    }
}

// Запись результата в выходной файл
void writeResult(const char* filename, vector<Lex>& lex) {
    ofstream fout(filename);
    if (!fout.is_open()) {
        cout << "Error in opening " << filename << endl;
        return;
    }

    for (size_t i = 0; i < lex.size(); ++i) {
        if (i > 0) fout << ' ';
        fout << lex[i].text << '[' << typeToStr(lex[i].type) << ']';
    }
    fout << endl;

    int error_pos = 0;
    SynState error_state = S;
    if (syntaxAnalysis(lex, error_pos, error_state)) fout << "OK";
    else {
        fout << error_pos << ' ';
        writeExpected(fout, error_state);
    }
    fout.close();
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

int main() {
    // Чтение входного текста из файла input.txt
    char* str = readFromFile("input.txt");
    if (!str) return 1;

    vector<Lex> result; // Вектор для хранения результата лексического анализа
    // Запуск синтаксического анализа
    lexAnalysis(str, result);
    // Запись результата в выходной файл
    writeResult("output.txt", result);

    // Освобождение динамически выделенной памяти под входную строку
    delete[] str;
    // Освобождение памяти под текст каждой лексемы
    for (size_t i = 0; i < result.size(); ++i) delete[] result[i].text;

    return 0;
}