#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <locale.h>
#include <wchar.h>
#include <wctype.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
 

#define MAX_BOOKS 10000
#define MAX_FIELDS 24

// Structure to store book information
struct Book {
    int id;
    char title[250];
    char author[200];
    int year;
    float rating;
    int ratingsCount;
};

struct Book books[MAX_BOOKS];
int count = 0;

// Read text entered by the user
void readText(char text[], int size) {
    if (fgets(text, size, stdin) == NULL) {
        text[0] = '\0';
        return;
    }
    text[strcspn(text, "\n")] = '\0';
}

// Convert one CSV line into separate fields
int parseCSV(char line[], char fields[][512]) {
    int i = 0, j = 0, k = 0;
    int insideQuotes = 0;
    while (line[i] != '\0' && line[i] != '\n') {
        if (line[i] == '"') {
            if (insideQuotes && line[i + 1] == '"') {
                if (k < 511)
                    fields[j][k++] = '"';
                i++;
            }
            else {
                insideQuotes = !insideQuotes;
            }
        }
        else if (line[i] == ',' && !insideQuotes) {
            fields[j][k] = '\0';
            j++;
            k = 0;
            if (j >= MAX_FIELDS)
                return j;
        }
        else {
            if (k < 511)
                fields[j][k++] = line[i];
        }
        i++;
    }
    fields[j][k] = '\0';
    return j + 1;
}

// Load books from CSV file
void loadBooks() {
    FILE *file = fopen("data/books.csv", "r");
    if (file == NULL) {
        printf("\nCannot open books.csv!\n");
        printf("Check whether it is inside the data folder.\n");
        return;
    }
    char line[8192];
    char fields[MAX_FIELDS][512];

    // Skip CSV header
    if (fgets(line, sizeof(line), file) == NULL) {
        fclose(file);
        printf("\nCSV file is empty.\n");
        return;
    }
    count = 0;
    while (fgets(line, sizeof(line), file) != NULL) {
        int totalFields = parseCSV(line, fields);
        if (totalFields <= 13)
            continue;
        if (count >= MAX_BOOKS)
            break;
        books[count].id = atoi(fields[0]);

        // Copy CSV text safely into the fixed-size structure fields.
        size_t authorLength = strlen(fields[7]);
        if (authorLength >= sizeof(books[count].author))
            authorLength = sizeof(books[count].author) - 1;
        memcpy(books[count].author, fields[7], authorLength);
        books[count].author[authorLength] = '\0';
        size_t titleLength = strlen(fields[10]);
        if (titleLength >= sizeof(books[count].title))
            titleLength = sizeof(books[count].title) - 1;
        memcpy(books[count].title, fields[10], titleLength);
        books[count].title[titleLength] = '\0';
        books[count].year = (int)atof(fields[8]);
        books[count].rating = atof(fields[12]);
        books[count].ratingsCount = atoi(fields[13]);
        count++;
    }
    fclose(file);
    printf("\n%d books loaded successfully!\n", count);
}

// Display one book
void displayOneBook(int i) {
    printf("\nBook ID: %d\n", books[i].id);
    printf("Title: %s\n", books[i].title);
    printf("Author: %s\n", books[i].author);
    printf("Publication Year: %d\n", books[i].year);
    printf("Average Rating: %.2f\n", books[i].rating);
    printf("Number of Ratings: %d\n", books[i].ratingsCount);
    printf("----------------------------------\n");
}

// Display first 20 books
void displayBooks() {
    if (count == 0) {
        printf("\nNo books loaded.\n");
        return;
    }
    printf("\n========== BOOK COLLECTION ==========\n");
    int limit = count;
    if (limit > 20)
        limit = 20;
    for (int i = 0; i < limit; i++) {
        displayOneBook(i);
    }
    printf("\nShowing %d out of %d books.\n", limit, count);
}

// Show top 10 highest-rated books
void topRatedBooks() {
    if (count == 0) {
        printf("\nNo books available.\n");
        return;
    }
    static struct Book temp[MAX_BOOKS];

    // Copy original books
    for (int i = 0; i < count; i++) {
        temp[i] = books[i];
    }
    int limit = count < 10 ? count : 10;

    // Partial Selection Sort
    for (int i = 0; i < limit; i++) {
        int best = i;
        for (int j = i + 1; j < count; j++) {
            if (temp[j].rating > temp[best].rating) {
                best = j;
            }
        }
        struct Book swap = temp[i];
        temp[i] = temp[best];
        temp[best] = swap;
    }
    printf("\n========== TOP 10 BOOKS ==========\n");
    for (int i = 0; i < limit; i++) {
        printf("\n%d. %s\n", i + 1, temp[i].title);
        printf("Author: %s\n", temp[i].author);
        printf("Rating: %.2f\n", temp[i].rating);
    }
}

// Compare titles without case sensitivity, including UTF-8 text.
int compareIgnoreCase(const char *a, const char *b) {
#ifdef _WIN32
    // The title field can contain at most 249 UTF-8 bytes. A UTF-8 string
    // cannot produce more UTF-16 code units than its byte count.
    wchar_t wideA[250];
    wchar_t wideB[250];
    int convertedA = MultiByteToWideChar(CP_UTF8, 0, a, -1,
                                         wideA, (int)(sizeof(wideA) / sizeof(wideA[0])));
    int convertedB = MultiByteToWideChar(CP_UTF8, 0, b, -1,
                                         wideB, (int)(sizeof(wideB) / sizeof(wideB[0])));
    if (convertedA > 0 && convertedB > 0) {
        int result = CompareStringW(LOCALE_USER_DEFAULT,
                                    NORM_IGNORECASE,
                                    wideA, -1,
                                    wideB, -1);
        if (result == CSTR_LESS_THAN)
            return -1;
        if (result == CSTR_GREATER_THAN)
            return 1;
        if (result == CSTR_EQUAL)
            return 0;
    }
#else
    // Portable fallback for systems using a UTF-8 locale (for example Linux).
    // setlocale(LC_ALL, "") is called once at program startup.
    wchar_t wideA[250];
    wchar_t wideB[250];
    size_t convertedA = mbstowcs(wideA, a, 249);
    size_t convertedB = mbstowcs(wideB, b, 249);
    if (convertedA != (size_t)-1 && convertedB != (size_t)-1) {
        wideA[convertedA] = L'\0';
        wideB[convertedB] = L'\0';
        for (size_t i = 0; wideA[i] != L'\0'; i++)
            wideA[i] = towlower(wideA[i]);
        for (size_t i = 0; wideB[i] != L'\0'; i++)
            wideB[i] = towlower(wideB[i]);
        int result = wcscoll(wideA, wideB);
        if (result < 0)
            return -1;
        if (result > 0)
            return 1;
        return 0;
    }
#endif

    // Fallback for malformed UTF-8: compare safely as unsigned bytes while
    // still ignoring ASCII letter case.
    while (*a && *b) {
        unsigned char first = (unsigned char)*a;
        unsigned char second = (unsigned char)*b;
        if (first < 128)
            first = (unsigned char)tolower(first);
        if (second < 128)
            second = (unsigned char)tolower(second);
        if (first != second)
            return (int)first - (int)second;
        a++;
        b++;
    }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

// Merge two sorted parts
void mergeBooks(int left, int mid, int right) {
    static struct Book temp[MAX_BOOKS];
    for (int i = left; i <= right; i++) {
        temp[i] = books[i];
    }
    int i = left;
    int j = mid + 1;
    int k = left;
    while (i <= mid && j <= right) {
        if (compareIgnoreCase(temp[i].title,
                              temp[j].title) <= 0) {
            books[k] = temp[i];
            i++;
        }
        else {
            books[k] = temp[j];
            j++;
        }
        k++;
    }
    while (i <= mid) {
        books[k] = temp[i];
        i++;
        k++;
    }
    while (j <= right) {
        books[k] = temp[j];
        j++;
        k++;
    }
}

// Merge Sort
void mergeSortBooks(int left, int right) {
    if (left < right) {
        int mid = left + (right - left) / 2;
        mergeSortBooks(left, mid);
        mergeSortBooks(mid + 1, right);
        mergeBooks(left, mid, right);
    }
}

// Quick Sort using book titles
void quickSortBooks(int low, int high) {
    int i = low;
    int j = high;
    char pivot[250];
    if (low >= high)
        return;

    // Choose the middle book title as pivot
    strcpy(pivot, books[low + (high - low) / 2].title);
    while (i <= j) {
        while (compareIgnoreCase(books[i].title, pivot) < 0)
            i++;
        while (compareIgnoreCase(books[j].title, pivot) > 0)
            j--;
        if (i <= j) {
            struct Book temp = books[i];
            books[i] = books[j];
            books[j] = temp;
            i++;
            j--;
        }
    }

    // Recursively sort both parts
    if (low < j)
        quickSortBooks(low, j);
    if (i < high)
        quickSortBooks(i, high);
}

// Iterative Binary Search
void binarySearchBooks() {
    if (count == 0) {
        printf("\nNo books available.\n");
        return;
    }

    // Sort before Binary Search
    mergeSortBooks(0, count - 1);
    char target[250];
    printf("\nEnter the exact book title: ");
    readText(target, sizeof(target));
    int low = 0;
    int high = count - 1;
    int found = -1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        int result = compareIgnoreCase(
            books[mid].title, target
        );
        if (result == 0) {
            found = mid;
            break;
        }
        else if (result < 0) {
            low = mid + 1;
        }
        else {
            high = mid - 1;
        }
    }
    if (found != -1) {
        printf("\nBook Found using Iterative Binary Search!\n");
        displayOneBook(found);
    }
    else {
        printf("\nBook not found.\n");
    }
}

// Recursive Binary Search
int recursiveBinarySearch(int low, int high, char target[]) {
    if (low > high)
        return -1;
    int mid = low + (high - low) / 2;
    int result = compareIgnoreCase(books[mid].title, target);
    if (result == 0)
        return mid;
    if (result < 0)
        return recursiveBinarySearch(mid + 1, high, target);
    return recursiveBinarySearch(low, mid - 1, target);
}

// Recursive Binary Search menu function
void recursiveBinarySearchBooks() {
    if (count == 0) {
        printf("\nNo books available.\n");
        return;
    }

    // Sort books before searching
    mergeSortBooks(0, count - 1);
    char target[250];
    printf("\nEnter the exact book title: ");
    readText(target, sizeof(target));
    int result = recursiveBinarySearch(0, count - 1, target);
    if (result != -1) {
        printf("\nBook Found using Recursive Binary Search!\n");
        displayOneBook(result);
    }
    else {
        printf("\nBook not found.\n");
    }
}

// Recommend other books written by the same author.
void recommendBooks() {
    if (count == 0) {
        printf("\nNo books available.\n");
        return;
    }

    char target[250];
    printf("\nEnter the exact title of a book you like: ");
    readText(target, sizeof(target));

    if (target[0] == '\0') {
        printf("\nBook title cannot be empty.\n");
        return;
    }

    // Binary Search requires the books to be sorted by title.
    mergeSortBooks(0, count - 1);
    int selected = recursiveBinarySearch(0, count - 1, target);

    if (selected == -1) {
        printf("\nBook not found. Please enter the exact title.\n");
        return;
    }

    printf("\nYou selected: %s\n", books[selected].title);
    printf("Author: %s\n", books[selected].author);

    static struct Book recommendations[MAX_BOOKS];
    int total = 0;

    for (int i = 0; i < count; i++) {
        if (i != selected &&
            compareIgnoreCase(books[i].author, books[selected].author) == 0) {
            recommendations[total++] = books[i];
        }
    }

    if (total == 0) {
        printf("\nNo other books by this author were found.\n");
        return;
    }

    // Show up to five recommendations with the highest ratings.
    int limit = total < 5 ? total : 5;
    for (int i = 0; i < limit; i++) {
        int best = i;
        for (int j = i + 1; j < total; j++) {
            if (recommendations[j].rating > recommendations[best].rating)
                best = j;
        }
        struct Book temp = recommendations[i];
        recommendations[i] = recommendations[best];
        recommendations[best] = temp;
    }

    printf("\n======= BOOK RECOMMENDATIONS =======\n");
    for (int i = 0; i < limit; i++) {
        printf("\n%d. %s\n", i + 1, recommendations[i].title);
        printf("Author: %s\n", recommendations[i].author);
        printf("Rating: %.2f\n", recommendations[i].rating);
    }
}

// Read an integer and check that it is within the allowed range.
int readIntegerInRange(const char *prompt, int minValue, int maxValue, int *result) {
    char input[100];
    char *endPointer;
    long value;
    printf("%s", prompt);
    readText(input, sizeof(input));
    if (input[0] == '\0') {
        printf("Invalid input. Please enter a number.\n");
        return 0;
    }
    value = strtol(input, &endPointer, 10);
    while (isspace((unsigned char)*endPointer))
        endPointer++;
    if (*endPointer != '\0' || value < minValue || value > maxValue) {
        printf("Invalid input. Enter a value from %d to %d.\n",
               minValue, maxValue);
        return 0;
    }
    *result = (int)value;
    return 1;
}

// 0/1 Knapsack: choose books within a budget.
// Cost and priority are entered because they are not in books.csv.
#define MAX_KNAPSACK_ITEMS 30
#define MAX_KNAPSACK_BUDGET 1000

int findBookIndexById(int bookId) {
    for (int i = 0; i < count; i++) {
        if (books[i].id == bookId)
            return i;
    }
    return -1;
}

void knapsackBookSelection(void) {
    int itemCount, budget;
    int selectedBookIndexes[MAX_KNAPSACK_ITEMS];
    int costs[MAX_KNAPSACK_ITEMS];
    int values[MAX_KNAPSACK_ITEMS];
    int dp[MAX_KNAPSACK_ITEMS + 1][MAX_KNAPSACK_BUDGET + 1] = {{0}};
    int chosen[MAX_KNAPSACK_ITEMS];
    int chosenCount = 0;
    printf("\n========== 0/1 KNAPSACK: BOOK SELECTION ==========\n");
    if (count == 0) {
        printf("No books are loaded. Load data/books.csv first.\n");
        return;
    }
    printf("This module selects books within a budget.\n");
    printf("You will enter an estimated cost and a priority value for each book.\n");
    if (!readIntegerInRange("How many candidate books (1-30)? ",
                            1, MAX_KNAPSACK_ITEMS, &itemCount))
        return;
    for (int i = 0; i < itemCount; i++) {
        int bookId;
        int bookIndex;
        if (!readIntegerInRange("Enter book ID: ", 1, 2147483647, &bookId))
            return;
        bookIndex = findBookIndexById(bookId);
        if (bookIndex == -1) {
            printf("Book ID %d was not found in the loaded dataset.\n", bookId);
            return;
        }
        for (int j = 0; j < i; j++) {
            if (selectedBookIndexes[j] == bookIndex) {
                printf("That book was already entered. Please restart this option\n");
                printf("and enter each book only once.\n");
                return;
            }
        }
        selectedBookIndexes[i] = bookIndex;
        printf("Selected candidate: %s\n", books[bookIndex].title);
        if (!readIntegerInRange("Estimated acquisition cost (1-1000): ",
                                1, MAX_KNAPSACK_BUDGET, &costs[i]))
            return;
        if (!readIntegerInRange("Priority/value (1-100000): ",
                                1, 100000, &values[i]))
            return;
    }
    if (!readIntegerInRange("Enter total budget (0-1000): ",
                            0, MAX_KNAPSACK_BUDGET, &budget))
        return;

    // dp[i][w] is the best value using the first i books with budget w.
    for (int i = 1; i <= itemCount; i++) {
        for (int w = 0; w <= budget; w++) {
            dp[i][w] = dp[i - 1][w];
            if (costs[i - 1] <= w) {
                int includeValue = values[i - 1] +
                                   dp[i - 1][w - costs[i - 1]];
                if (includeValue > dp[i][w])
                    dp[i][w] = includeValue;
            }
        }
    }

    // Reconstruct which books were selected by the DP table.
    {
        int remainingBudget = budget;
        for (int i = itemCount; i >= 1; i--) {
            if (dp[i][remainingBudget] != dp[i - 1][remainingBudget]) {
                chosen[chosenCount++] = i - 1;
                remainingBudget -= costs[i - 1];
            }
        }
    }
    printf("\n======= OPTIMAL BOOK SELECTION =======\n");
    if (chosenCount == 0) {
        printf("No book can be selected within the entered budget.\n");
    }
    else {
        int totalCost = 0;
        for (int i = chosenCount - 1; i >= 0; i--) {
            int item = chosen[i];
            int bookIndex = selectedBookIndexes[item];
            printf("\n%s\n", books[bookIndex].title);
            printf("Book ID: %d | Cost: %d | Priority value: %d\n",
                   books[bookIndex].id, costs[item], values[item]);
            totalCost += costs[item];
        }
        printf("\nBooks selected: %d\n", chosenCount);
        printf("Total cost: %d\n", totalCost);
        printf("Remaining budget: %d\n", budget - totalCost);
    }
    printf("Maximum total priority value: %d\n", dp[itemCount][budget]);
    printf("Time complexity: O(n x B), where n = candidate books and B = budget.\n");
    printf("Space complexity: O(n x B).\n");
}

// Run the selected sorting algorithm and display the sorted books.
void sortAndDisplayBooks(int useQuickSort) {
    if (count == 0) {
        printf("\nNo books available.\n");
        return;
    }
    if (useQuickSort) {
        quickSortBooks(0, count - 1);
        printf("\nBooks sorted using Quick Sort!\n");
    } else {
        mergeSortBooks(0, count - 1);
        printf("\nBooks sorted using Merge Sort!\n");
    }
    displayBooks();
}

// Main function
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#else
    setlocale(LC_ALL, "");
#endif
    char input[20];
    int choice;
    printf("\n====================================\n");
    printf("       DIGITAL LIBRARY SYSTEM       \n");
    printf("====================================\n");
    loadBooks();
    while (1) {
        printf("\n===== DIGITAL LIBRARY SYSTEM =====\n");
        printf("1. Display Books\n");
        printf("2. Search Book (Iterative Binary Search)\n");
        printf("3. Search Book (Recursive Binary Search)\n");
        printf("4. Show Top Rated Books\n");
        printf("5. Recommend Books\n");
        printf("6. Sort Books (Merge Sort)\n");
        printf("7. Sort Books (Quick Sort)\n");
        printf("8. Reload Dataset\n");
        printf("9. 0/1 Knapsack (Book Selection within Budget)\n");
        printf("10. Exit\n");
        printf("\nEnter your choice: ");
        readText(input, sizeof(input));
        choice = atoi(input);
        switch (choice) {
            case 1:
                displayBooks();
                break;
            case 2:
                binarySearchBooks();
                break;
            case 3:
                recursiveBinarySearchBooks();
                break;
            case 4:
                topRatedBooks();
                break;
            case 5:
                recommendBooks();
                break;
            case 6:
                sortAndDisplayBooks(0);
                break;
            case 7:
                sortAndDisplayBooks(1);
                break;
            case 8:
                loadBooks();
                break;
            case 9:
                knapsackBookSelection();
                break;
            case 10:
                printf("\nThank you for using Digital Library!\n");
                return 0;
            default:
                printf("\nInvalid choice. Try again.\n");
        }
    }
}
