#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Return_Button.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <string>
using namespace std;

const int ROWS = 6;        // скільки слів
const int COLS = 10;       // місце під одне слово
const int MAX_FAILS = 6;   // скільки разів можна помилитися

// матриця символів: кожний рядок - слово, вільні клітинки заповнюються нулями
const char WORDS[ROWS][COLS] = {
    {'r', 'i', 'v', 'e', 'r'},
    {'m', 'u', 's', 'i', 'c'},
    {'g', 'a', 'r', 'd', 'e', 'n'},
    {'f', 'i', 's', 'h'},
    {'b', 'r', 'i', 'd', 'g', 'e'},
    {'s', 'u', 'n'}
};

string word;     // загадане слово
string hidden;   // те, що бачить гравець
int fails;       // невдалі спроби

Fl_Window* window;
Fl_Box *cells[COLS], *numbers[COLS];   // клітинки з літерами і номери під ними
Fl_Box *livesText, *messageText;
Fl_Input *letterBox, *positionBox;
Fl_Button* checkButton;

void say(string text, Fl_Color color) {
    messageText->copy_label(text.c_str());
    messageText->labelcolor(color);
}

// малює слово і залишок спроб
void draw() {
    int size = hidden.size();
    int left = (460 - size * 50) / 2;   // щоб слово було посередині
    for (int i = 0; i < COLS; i++) {
        if (i >= size) {                // зайві клітинки ховаємо
            cells[i]->hide();
            numbers[i]->hide();
            continue;
        }
        cells[i]->position(left + i * 50, 25);
        cells[i]->copy_label(hidden.substr(i, 1).c_str());
        cells[i]->color(hidden[i] == '*' ? FL_WHITE : fl_rgb_color(183, 228, 199));
        cells[i]->show();
        numbers[i]->position(left + i * 50, 72);
        numbers[i]->show();
    }
    livesText->copy_label(("Залишилось спроб: " + to_string(MAX_FAILS - fails)).c_str());
    window->redraw();
}

void newGame() {
    word = WORDS[rand() % ROWS];         // випадковий рядок матриці
    hidden = string(word.size(), '*');   // стільки зірочок, скільки літер
    fails = 0;
    checkButton->activate();
    say("Введіть літеру та її позицію", FL_BLACK);
    letterBox->value("");
    positionBox->value("");
    draw();
}

void check() {
    string letter = letterBox->value();
    string position = positionBox->value();
    int i = atoi(position.c_str());

    if (letter.size() != 1 || position == "" || i < 0 || i >= (int) word.size()) {
        say("Одна англійська літера і позиція від 0 до " + to_string(word.size() - 1), FL_BLUE);
        return;   // спробу не забираємо
    }

    if (word[i] == tolower(letter[0])) {
        hidden[i] = word[i];   // вгадали: відкриваємо літеру
        say("Правильно!", FL_DARK_GREEN);
    } else {
        fails++;
        say("Не вгадали", FL_RED);
    }

    if (hidden == word) {
        say("Ви виграли!", FL_DARK_GREEN);
        checkButton->deactivate();   // далі вгадувати не можна
    } else if (fails == MAX_FAILS) {
        say("Ви програли. Слово: " + word, FL_RED);
        checkButton->deactivate();
    }
    draw();
    letterBox->value("");
    positionBox->value("");
    letterBox->take_focus();   // курсор одразу в полі для літери
}

void makeWindow() {
    window = new Fl_Window(460, 310, "Вгадай слово");
    for (int i = 0; i < COLS; i++) {
        cells[i] = new Fl_Box(FL_BORDER_BOX, 0, 25, 44, 46, "");
        cells[i]->labelsize(28);
        cells[i]->labelfont(FL_HELVETICA_BOLD);
        numbers[i] = new Fl_Box(0, 72, 44, 20);
        numbers[i]->copy_label(to_string(i).c_str());
    }
    livesText = new Fl_Box(0, 105, 460, 25);
    letterBox = new Fl_Input(140, 145, 45, 30, "Літера ");
    letterBox->maximum_size(1);
    positionBox = new Fl_Int_Input(290, 145, 45, 30, "Позиція ");
    // Return_Button спрацьовує і від клавіші Enter
    checkButton = new Fl_Return_Button(85, 195, 140, 34, "Перевірити");
    checkButton->callback([](Fl_Widget*, void*) { check(); });
    Fl_Button* again = new Fl_Button(235, 195, 140, 34, "Нова гра");
    again->callback([](Fl_Widget*, void*) { newGame(); });
    messageText = new Fl_Box(0, 250, 460, 35);
    messageText->labelsize(17);
    messageText->labelfont(FL_HELVETICA_BOLD);
    window->end();
}

int main() {
    srand(time(0));   // щоб слово щоразу було інше
    Fl::scheme("gtk+");
    makeWindow();
    newGame();
    window->show();
    return Fl::run();   // чекає на дії гравця, поки вікно відкрите
}
