#define _MBCS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <vector>
#include <string>
#include <algorithm>
#include <sstream>
#include <ctime>

#pragma setlocale("LC_ALL", "1251")
#pragma comment(lib, "comctl32.lib")

using namespace std;

// Константы
const int MAX_CITIES = 10;        // Максимальное количество городов
const int INF = 999999;           // Бесконечность (для недоступных путей)

// Глобальные переменные
HWND hEdit[MAX_CITIES][MAX_CITIES];           // Поля ввода матрицы
HWND hResultPath, hResultCost, hResultTime;   // Поля результатов
HWND hSizeInput, hGenerateBtn, hSolveBtn, hClearBtn;  // Элементы управления
HWND hMatrixGroup, hControlGroup;             // Группы элементов
int currentSize = 5;                          // Текущий размер матрицы
int distanceMatrix[MAX_CITIES][MAX_CITIES];   // Матрица расстояний
int bestCost = INF;                           // Лучшая найденная стоимость
vector<int> bestPath;                         // Лучший найденный путь
vector<HFONT> fonts;                          // Хранилище шрифтов для очистки

// Прототипы функций
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void CreateMatrixControls(HWND);
void DestroyMatrixControls();
void GenerateRandomMatrix();
void ReadMatrixFromControls();
void SolveTSP();
void BranchAndBound(vector<int>&, vector<int>&, int);
int CalculateLowerBound(vector<int>&, vector<int>&, int);
int GetDistance(int, int);
void DisplayResult();
void ClearMatrix();
void SetFont(HWND);

// Функция установки шрифта
void SetFont(HWND hWnd) {
    HFONT hFont = CreateFont(
        16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        RUSSIAN_CHARSET,  // Строка для кирилицы
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
        L"Microsoft Sans Serif"
    );
    SendMessage(hWnd, WM_SETFONT, (WPARAM)hFont, TRUE);
    fonts.push_back(hFont);
}

// Точка входа
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Инициализация общих элементов управления
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    // Регистрация класса окна
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"TSPWindowClass";

    RegisterClassExW(&wc);

    // Создание главного окна
    HWND hWnd = CreateWindowExW(0, L"TSPWindowClass", L"The kommivoyazhor problem - branch and bound method",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        950, 700, NULL, NULL, hInstance, NULL);

    if (!hWnd) return 0;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // Главный цикл сообщений
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // Очистка шрифтов
    for (HFONT hFont : fonts) {
        DeleteObject(hFont);
    }

    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        CreateMatrixControls(hWnd);

        // Группа для матрицы
        hMatrixGroup = CreateWindowW(L"BUTTON", L"The distance matrix",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            10, 10, 620, 420, hWnd, NULL, NULL, NULL);

        // Группа для управления
        hControlGroup = CreateWindowW(L"BUTTON", L"Management",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            650, 10, 270, 620, hWnd, NULL, NULL, NULL);

        // Поле ввода размера матрицы
        CreateWindowW(L"STATIC", L"Matrix size (2-10):", WS_CHILD | WS_VISIBLE,
            665, 40, 130, 25, hWnd, NULL, NULL, NULL);
        hSizeInput = CreateWindowW(L"EDIT", L"5", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
            805, 38, 50, 25, hWnd, NULL, NULL, NULL);

        // Кнопка генерации случайной матрицы
        hGenerateBtn = CreateWindowW(L"BUTTON", L"The random matrix",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            665, 80, 180, 35, hWnd, NULL, NULL, NULL);

        // Кнопка решения
        hSolveBtn = CreateWindowW(L"BUTTON", L"Solve",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            665, 130, 180, 40, hWnd, NULL, NULL, NULL);

        // Кнопка очистки матрицы
        hClearBtn = CreateWindowW(L"BUTTON", L"Clear the matrix",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            665, 185, 180, 35, hWnd, NULL, NULL, NULL);

        // Поля результатов
        CreateWindowW(L"STATIC", L"Result:", WS_CHILD | WS_VISIBLE,
            665, 240, 80, 25, hWnd, NULL, NULL, NULL);
        hResultPath = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_READONLY,
            665, 265, 240, 40, hWnd, NULL, NULL, NULL);

        CreateWindowW(L"STATIC", L"Total cost:", WS_CHILD | WS_VISIBLE,
            665, 320, 120, 25, hWnd, NULL, NULL, NULL);
        hResultCost = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_READONLY,
            665, 345, 240, 25, hWnd, NULL, NULL, NULL);

        CreateWindowW(L"STATIC", L"Lead time:", WS_CHILD | WS_VISIBLE,
            665, 390, 120, 25, hWnd, NULL, NULL, NULL);
        hResultTime = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_READONLY,
            665, 415, 240, 25, hWnd, NULL, NULL, NULL);

        // Инструкции для пользователя
        CreateWindowW(L"STATIC", L"Instructions: enter the distances between the cities",
            WS_CHILD | WS_VISIBLE, 665, 460, 240, 80, hWnd, NULL, NULL, NULL);
        CreateWindowW(L"STATIC", L"(the diagonal is filled in automatically)",
            WS_CHILD | WS_VISIBLE, 665, 500, 240, 45, hWnd, NULL, NULL, NULL);

        // Дополнительная информация о генерации
        CreateWindowW(L"STATIC", L"Click 'Random Matrix' to generate (10-99)",
            WS_CHILD | WS_VISIBLE, 665, 560, 240, 40, hWnd, NULL, NULL, NULL);

        // Установка шрифтов для всех элементов
        SetFont(hMatrixGroup);
        SetFont(hControlGroup);
        SetFont(hSizeInput);
        SetFont(hGenerateBtn);
        SetFont(hSolveBtn);
        SetFont(hClearBtn);
        SetFont(hResultPath);
        SetFont(hResultCost);
        SetFont(hResultTime);

        // Инициализация матрицы случайными значениями
        GenerateRandomMatrix();
        break;

    case WM_GETMINMAXINFO:  // Размер окна статичный
    {
        MINMAXINFO* lpMMI = (MINMAXINFO*)lParam;
        lpMMI->ptMinTrackSize.x = 950;
        lpMMI->ptMinTrackSize.y = 700;
        lpMMI->ptMaxTrackSize.x = 950;
        lpMMI->ptMaxTrackSize.y = 700;
        return 0;
    }

    case WM_COMMAND:
        if ((HWND)lParam == hGenerateBtn) {
            // Получение нового размера матрицы
            wchar_t buffer[10];
            GetWindowTextW(hSizeInput, buffer, 10);
            int newSize = _wtoi(buffer);
            if (newSize >= 2 && newSize <= MAX_CITIES) {
                currentSize = newSize;
                GenerateRandomMatrix();  // Генерация случайных значений
            }
            else {
                MessageBoxW(hWnd, L"The size should be between 2 and 10", L"Error", MB_OK);
            }
        }
        else if ((HWND)lParam == hSolveBtn) {
            ReadMatrixFromControls();   // Чтение матрицы из полей ввода
            SolveTSP();                 // Решение задачи
        }
        else if ((HWND)lParam == hClearBtn) {
            ClearMatrix();              // Очистка матрицы
        }
        break;

    case WM_DESTROY:
        DestroyMatrixControls();        // Уничтожение элементов управления
        PostQuitMessage(0);             // Завершение приложения
        break;

    default:
        return DefWindowProcW(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Создание элементов управления для матрицы
void CreateMatrixControls(HWND hWnd) {
    int x, y;

    // Создание заголовков столбцов
    for (int j = 0; j < MAX_CITIES; j++) {
        HWND hColLabel = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTER,
            40 + j * 55, 40, 50, 25, hWnd, NULL, NULL, NULL);
        wchar_t colText[10];
        swprintf(colText, 10, L"%d", j + 1);
        SetWindowTextW(hColLabel, colText);
        SetFont(hColLabel);
    }

    // Создание заголовков строк и полей ввода
    for (int i = 0; i < MAX_CITIES; i++) {
        // Заголовок строки
        HWND hRowLabel = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTER,
            10, 70 + i * 35, 25, 25, hWnd, NULL, NULL, NULL);
        wchar_t rowText[10];
        swprintf(rowText, 10, L"%d", i + 1);
        SetWindowTextW(hRowLabel, rowText);
        SetFont(hRowLabel);

        for (int j = 0; j < MAX_CITIES; j++) {
            x = 40 + j * 55;
            y = 70 + i * 35;
            hEdit[i][j] = CreateWindowW(L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_CENTER,
                x, y, 50, 25, hWnd, NULL, NULL, NULL);
            SetFont(hEdit[i][j]);

            // Разрешаем ввод только чисел
            LONG_PTR style = GetWindowLongPtr(hEdit[i][j], GWL_STYLE);
            SetWindowLongPtr(hEdit[i][j], GWL_STYLE, style | ES_NUMBER);
        }
    }
}

// Уничтожение элементов управления матрицы
void DestroyMatrixControls() {
    for (int i = 0; i < MAX_CITIES; i++) {
        for (int j = 0; j < MAX_CITIES; j++) {
            if (hEdit[i][j]) {
                DestroyWindow(hEdit[i][j]);
                hEdit[i][j] = NULL;
            }
        }
    }
}

// Функция генерации случайной матрицы
void GenerateRandomMatrix() {
    srand((unsigned)time(NULL));  // Инициализация генератора случайных чисел

    // Заполнение матрицы случайными значениями от 10 до 99
    for (int i = 0; i < currentSize; i++) {
        for (int j = 0; j < currentSize; j++) {
            if (i == j) {
                // Диагональ - расстояние до самого себя равно бесконечности
                distanceMatrix[i][j] = INF;
                SetWindowTextW(hEdit[i][j], L"D");
                EnableWindow(hEdit[i][j], FALSE);  // Блокируем редактирование
            }
            else {
                // Случайное значение от 10 до 99
                distanceMatrix[i][j] = rand() % 90 + 10;
                wchar_t buffer[10];
                swprintf(buffer, 10, L"%d", distanceMatrix[i][j]);
                SetWindowTextW(hEdit[i][j], buffer);
                EnableWindow(hEdit[i][j], TRUE);   // Разрешаем редактирование
            }
        }
    }

    // Скрытие неиспользуемых ячеек
    for (int i = 0; i < MAX_CITIES; i++) {
        for (int j = 0; j < MAX_CITIES; j++) {
            if (i >= currentSize || j >= currentSize) {
                ShowWindow(hEdit[i][j], SW_HIDE);  // Скрываем лишние
            }
            else {
                ShowWindow(hEdit[i][j], SW_SHOW);  // Показываем нужные
            }
        }
    }

    // Очистка предыдущих результатов
    SetWindowTextW(hResultPath, L"");
    SetWindowTextW(hResultCost, L"");
    SetWindowTextW(hResultTime, L"");
}

// Чтение матрицы из полей ввода
void ReadMatrixFromControls() {
    for (int i = 0; i < currentSize; i++) {
        for (int j = 0; j < currentSize; j++) {
            if (i != j) {
                wchar_t buffer[20];
                GetWindowTextW(hEdit[i][j], buffer, 20);
                if (buffer[0] != L'\0') {
                    int val = _wtoi(buffer);
                    if (val > 0 && val < INF) {
                        distanceMatrix[i][j] = val;
                    }
                    else {
                        distanceMatrix[i][j] = INF;
                    }
                }
                else {
                    distanceMatrix[i][j] = INF;
                }
            }
        }
    }
}

// Решение задачи коммивояжера
void SolveTSP() {
    clock_t startTime = clock();  // Засекаем время начала

    bestCost = INF;
    bestPath.clear();

    // Проверка корректности матрицы
    bool valid = true;
    for (int i = 0; i < currentSize && valid; i++) {
        for (int j = 0; j < currentSize && valid; j++) {
            if (i != j && distanceMatrix[i][j] >= INF) {
                valid = false;
            }
        }
    }

    if (!valid) {
        MessageBoxW(NULL, L"Incorrect distance matrix!Fill in all the cells.", L"Error", MB_OK);
        return;
    }

    vector<int> currentPath;
    currentPath.push_back(0);  // Начинаем с города 0

    vector<int> remaining;
    for (int i = 1; i < currentSize; i++) {
        remaining.push_back(i);
    }

    BranchAndBound(currentPath, remaining, 0);  // Запуск алгоритма

    clock_t endTime = clock();  // Засекаем время окончания
    double elapsed = (double)(endTime - startTime) / CLOCKS_PER_SEC * 1000;

    DisplayResult();  // Отображение результата

    wchar_t timeBuffer[50];
    swprintf(timeBuffer, 50, L"%.2f ms", elapsed);
    SetWindowTextW(hResultTime, timeBuffer);
}

// Алгоритм ветвей и границ
void BranchAndBound(vector<int>& currentPath, vector<int>& remaining, int currentCost) {
    int lastNode = currentPath.back();

    // Если все города посещены
    if (remaining.empty()) {
        int totalCost = currentCost + GetDistance(lastNode, currentPath[0]);
        if (totalCost < bestCost) {
            bestCost = totalCost;
            bestPath = currentPath;
        }
        return;
    }

    // Вычисление нижней границы для отсечения
    int lowerBound = CalculateLowerBound(currentPath, remaining, currentCost);

    // Отсечение ветви, если нижняя граница хуже найденного решения
    if (lowerBound >= bestCost) {
        return;
    }

    // Сортировка кандидатов по расстоянию (жадная эвристика)
    vector<pair<int, int>> candidates;
    for (int city : remaining) {
        int dist = GetDistance(lastNode, city);
        if (dist < INF) {
            candidates.push_back({ dist, city });
        }
    }
    sort(candidates.begin(), candidates.end());

    // Рекурсивный перебор всех кандидатов
    for (auto& candidate : candidates) {
        int nextCity = candidate.second;
        int newCost = currentCost + GetDistance(lastNode, nextCity);

        if (newCost < bestCost) {
            currentPath.push_back(nextCity);
            vector<int> newRemaining = remaining;
            newRemaining.erase(remove(newRemaining.begin(), newRemaining.end(), nextCity), newRemaining.end());

            BranchAndBound(currentPath, newRemaining, newCost);

            currentPath.pop_back();  // Откат (backtracking)
        }
    }
}

// Вычисление нижней границы для текущего частичного пути
int CalculateLowerBound(vector<int>& currentPath, vector<int>& remaining, int currentCost) {
    int bound = currentCost;
    int n = currentSize;

    // Добавляем расстояния уже пройденного пути
    for (size_t i = 0; i < currentPath.size() - 1; i++) {
        bound += GetDistance(currentPath[i], currentPath[i + 1]);
    }

    // Для последнего города в пути - минимальное ребро к любому непосещенному
    int lastNode = currentPath.back();
    int minFromLast = INF;
    for (int city : remaining) {
        int dist = GetDistance(lastNode, city);
        if (dist < minFromLast) minFromLast = dist;
    }
    if (minFromLast < INF) bound += minFromLast;

    // Для каждого оставшегося города - добавляем минимальные входящие и исходящие ребра
    for (int node : remaining) {
        int minIn = INF, minOut = INF;

        // Поиск минимального входящего ребра
        for (int i = 0; i < n; i++) {
            if (i != node) {
                int dist = GetDistance(i, node);
                if (dist < minIn) {
                    minIn = dist;
                }
            }
        }

        // Поиск минимального исходящего ребра
        for (int i = 0; i < n; i++) {
            if (i != node) {
                int dist = GetDistance(node, i);
                if (dist < minOut) {
                    minOut = dist;
                }
            }
        }

        if (minIn < INF) bound += minIn;
        if (minOut < INF) bound += minOut;
    }

    // Делим на 2, так как каждое ребро было учтено дважды
    return bound / 2;
}

// Получение расстояния между городами
int GetDistance(int from, int to) {
    if (from == to) return INF;
    return distanceMatrix[from][to];
}

// Отображение результата
void DisplayResult() {
    if (bestCost < INF && bestCost > 0) {
        wstring pathStr;
        for (size_t i = 0; i < bestPath.size(); i++) {
            wchar_t buffer[10];
            swprintf(buffer, 10, L"%d", bestPath[i] + 1);
            pathStr += buffer;
            if (i < bestPath.size() - 1) pathStr += L" -> ";
        }
        pathStr += L" -> 1";

        SetWindowTextW(hResultPath, pathStr.c_str());

        wchar_t costBuffer[50];
        swprintf(costBuffer, 50, L"%d", bestCost);
        SetWindowTextW(hResultCost, costBuffer);

        MessageBoxW(NULL, L"The solution has been found! The path is displayed in the results.", L"Success", MB_OK);
    }
    else {
        SetWindowTextW(hResultPath, L"No solution found");
        SetWindowTextW(hResultCost, L"There is no way");
        MessageBoxW(NULL, L"Could not find an optimal path. Check the distance matrix.", L"Error", MB_OK);
    }
}

// Очистка матрицы
void ClearMatrix() {
    for (int i = 0; i < currentSize; i++) {
        for (int j = 0; j < currentSize; j++) {
            if (i != j) {
                SetWindowTextW(hEdit[i][j], L"");
                EnableWindow(hEdit[i][j], TRUE);
            }
        }
    }
    SetWindowTextW(hResultPath, L"");
    SetWindowTextW(hResultCost, L"");
    SetWindowTextW(hResultTime, L"");
}