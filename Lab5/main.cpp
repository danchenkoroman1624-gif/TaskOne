#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Round_Button.H>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <string>
using namespace std;

// усі виграшні трійки. Клітинки пронумеровані так:  0 1 2
//                                                   3 4 5
//                                                   6 7 8
const int LINES[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8},   // рядки
    {0, 3, 6}, {1, 4, 7}, {2, 5, 8},   // стовпці
    {0, 4, 8}, {2, 4, 6}               // діагоналі
};

char board[9];             // поле: ' ', 'X' або 'O'
char turn;                 // чий зараз хід
bool playing;              // чи триває гра
bool withComputer = true;  // режим: проти комп'ютера чи удвох
int winsX = 0, winsO = 0, draws = 0;

Fl_Window* window;
Fl_Button* cells[9];
Fl_Box *messageText, *scoreText;

// ---------- правила ----------

// повертає номер трійки, яку зібрав гравець, або -1
int winningLine(char player) {
    for (int i = 0; i < 8; i++) {
        if (board[LINES[i][0]] == player && board[LINES[i][1]] == player && board[LINES[i][2]] == player) {
            return i;
        }
    }
    return -1;
}

bool isFull() {
    for (char cell : board) {
        if (cell == ' ') return false;
    }
    return true;
}

// шукає клітинку, якою гравець виграє просто зараз
int findWin(char player) {
    for (int i = 0; i < 9; i++) {
        if (board[i] != ' ') continue;
        board[i] = player;                         // пробуємо поставити
        bool wins = winningLine(player) != -1;
        board[i] = ' ';                            // і забираємо назад
        if (wins) return i;
    }
    return -1;
}

// комп'ютер грає за O
int computerChoice() {
    int cell = findWin('O');                       // 1. виграти самому
    if (cell == -1) cell = findWin('X');           // 2. завадити гравцю
    if (cell == -1 && board[4] == ' ') cell = 4;   // 3. центр: він входить у найбільше трійок
    while (cell == -1) {                           // 4. будь-яка вільна клітинка
        int random = rand() % 9;
        if (board[random] == ' ') cell = random;
    }
    return cell;
}

// ---------- хід гри ----------

void showScore() {
    string text = "X: " + to_string(winsX) + "     O: " + to_string(winsO) + "     Нічиї: " + to_string(draws);
    scoreText->copy_label(text.c_str());
    window->redraw();
}

void say(string text) {
    messageText->copy_label(text.c_str());
    window->redraw();
}

// ставить знак, перевіряє кінець гри і передає хід
void move(int i) {
    board[i] = turn;
    cells[i]->label(turn == 'X' ? "X" : "O");
    cells[i]->labelcolor(turn == 'X' ? FL_BLUE : FL_RED);

    int line = winningLine(turn);
    if (line != -1) {
        playing = false;
        if (turn == 'X') winsX++;
        else winsO++;
        for (int k : LINES[line]) cells[k]->color(fl_rgb_color(187, 247, 208));   // виграшна трійка
        say(turn == 'X' ? "Переміг X!" : "Переміг O!");
        showScore();
    } else if (isFull()) {
        playing = false;
        draws++;
        say("Нічия");
        showScore();
    } else {
        turn = turn == 'X' ? 'O' : 'X';
        say(turn == 'X' ? "Хід: X" : "Хід: O");
    }
}

void computerMove(void*) {
    move(computerChoice());
}

// натискання гравця на клітинку
void click(int i) {
    bool computerTurn = withComputer && turn == 'O';
    if (!playing || board[i] != ' ' || computerTurn) return;
    move(i);
    // комп'ютер ходить через 0,4 секунди, щоб хід було видно
    if (playing && withComputer) Fl::add_timeout(0.4, computerMove);
}

void newGame() {
    Fl::remove_timeout(computerMove);   // старий хід комп'ютера не має потрапити в нову гру
    for (int i = 0; i < 9; i++) {
        board[i] = ' ';
        cells[i]->label("");
        cells[i]->color(FL_WHITE);
    }
    turn = 'X';
    playing = true;
    say("Хід: X");
}

// інший режим - нова гра і новий рахунок
void changeMode(bool computer) {
    withComputer = computer;
    winsX = winsO = draws = 0;
    showScore();
    newGame();
}

// ---------- вікно ----------

void makeWindow() {
    window = new Fl_Window(350, 470, "Хрестики-нулики");

    Fl_Round_Button* computer = new Fl_Round_Button(25, 10, 180, 25, "Проти комп'ютера");
    computer->type(FL_RADIO_BUTTON);   // з двох режимів вибрати можна лише один
    computer->value(1);
    computer->callback([](Fl_Widget*, void*) { changeMode(true); });
    Fl_Round_Button* two = new Fl_Round_Button(225, 10, 100, 25, "Удвох");
    two->type(FL_RADIO_BUTTON);
    two->callback([](Fl_Widget*, void*) { changeMode(false); });

    messageText = new Fl_Box(0, 42, 350, 35);
    messageText->labelsize(22);
    messageText->labelfont(FL_HELVETICA_BOLD);

    for (int i = 0; i < 9; i++) {
        // i % 3 - номер стовпця, i / 3 - номер рядка
        cells[i] = new Fl_Button(25 + i % 3 * 100, 85 + i / 3 * 100, 98, 98);
        cells[i]->box(FL_BORDER_BOX);
        cells[i]->labelsize(60);
        cells[i]->labelfont(FL_HELVETICA_BOLD);
        // разом із кнопкою передаємо її номер
        cells[i]->callback([](Fl_Widget*, void* number) { click((int) (intptr_t) number); }, (void*) (intptr_t) i);
    }

    scoreText = new Fl_Box(0, 390, 350, 25);
    Fl_Button* again = new Fl_Button(100, 422, 150, 34, "Нова гра");
    again->callback([](Fl_Widget*, void*) { newGame(); });
    window->end();
}

int main() {
    srand(time(0));   // щоб випадкові ходи щоразу були різні
    Fl::scheme("gtk+");
    makeWindow();
    showScore();
    newGame();
    window->show();
    return Fl::run();   // чекає на дії гравця, поки вікно відкрите
}
