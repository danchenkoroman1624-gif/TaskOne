#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Secret_Input.H>
#include <FL/Fl_Multiline_Output.H>
#include <FL/Fl_Browser.H>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
using namespace std;

// ---------- дані ----------

// одна анкета
struct Person {
    string login, hash, role, name, surname;
    int age;
    bool isStudent;
};

const string DATA = "students.csv";
vector<Person> people;   // усі анкети

void saveFile() {
    ofstream file(DATA);
    for (const Person& p : people) {
        file << p.login << ';' << p.hash << ';' << p.role << ';' << p.name << ';'
             << p.surname << ';' << p.age << ';' << p.isStudent << '\n';
    }
}

// повертає false, якщо файлу не було і довелося створити новий
bool loadFile() {
    ifstream file(DATA);
    if (!file) {
        saveFile();
        return false;
    }
    Person p;
    string age, student;
    while (getline(file, p.login, ';')) {   // кожне поле читаємо до ;
        getline(file, p.hash, ';');
        getline(file, p.role, ';');
        getline(file, p.name, ';');
        getline(file, p.surname, ';');
        getline(file, age, ';');
        getline(file, student);
        p.age = atoi(age.c_str());
        p.isStudent = student == "1";
        people.push_back(p);
    }
    return true;
}

// хеш замість пароля; логін додаємо, щоб однакові паролі мали різний хеш
string makeHash(string login, string password) {
    return to_string(hash<string>()(login + ":" + password));
}

// повертає номер людини у списку або -1
int findLogin(string login) {
    for (size_t i = 0; i < people.size(); i++) {
        if (people[i].login == login) return i;
    }
    return -1;
}

// ---------- вікно ----------

Fl_Window* window;
Fl_Box* status;   // повідомлення внизу
Fl_Group *loginPage, *formPage, *userPage, *adminPage;

Fl_Input *loginBox, *passwordBox;   // сторінка входу
Fl_Input *newLogin, *newPassword, *newName, *newSurname, *newAge;   // нова анкета
Fl_Check_Button* newStudent;
Fl_Button* backButton;
Fl_Multiline_Output* card;   // сторінка користувача
Fl_Input* searchBox;         // сторінка адміністратора
Fl_Browser* table;

bool byAdmin = false;   // анкету додає адміністратор, а не сам користувач

void say(string text) {
    status->copy_label(text.c_str());
}

// показує одну сторінку, решту ховає
void open(Fl_Group* page) {
    for (Fl_Group* p : {loginPage, formPage, userPage, adminPage}) p->hide();
    page->show();
}

void openLogin() {
    loginBox->value("");
    passwordBox->value("");
    open(loginPage);
}

void openForm() {
    for (Fl_Input* box : {newLogin, newPassword, newName, newSurname, newAge}) box->value("");
    newStudent->value(0);
    // першого адміністратора пропустити не можна
    if (people.empty()) backButton->hide();
    else backButton->show();
    open(formPage);
}

void openUser(const Person& p) {
    string text = "Ім'я: " + p.name + "\nПрізвище: " + p.surname + "\nВік: " + to_string(p.age)
                + "\nСтудент: " + (p.isStudent ? "так" : "ні");
    card->value(text.c_str());
    open(userPage);
}

// показує анкети, у яких ім'я починається з тексту в полі пошуку
void fillTable() {
    string text = searchBox->value();
    table->clear();
    for (const Person& p : people) {
        if (p.name.find(text) == 0) {   // порожній пошук підходить усім
            string row = p.login + "\t" + p.name + "\t" + p.surname + "\t" + to_string(p.age)
                       + "\t" + (p.isStudent ? "так" : "ні") + "\t" + p.role;
            table->add(row.c_str());
        }
    }
}

void openAdmin() {
    searchBox->value("");
    fillTable();
    open(adminPage);
}

// ---------- дії кнопок ----------

void enter() {
    string login = loginBox->value();
    int i = findLogin(login);
    if (i == -1 || people[i].hash != makeHash(login, passwordBox->value())) {
        say("Неправильний логін або пароль");
        return;
    }
    say("Вхід виконано");
    if (people[i].role == "admin") openAdmin();
    else openUser(people[i]);
}

void leaveForm() {
    if (byAdmin) openAdmin();
    else openLogin();
}

void savePerson() {
    Person p;
    p.login = newLogin->value();
    p.name = newName->value();
    p.surname = newSurname->value();
    p.age = atoi(newAge->value());
    p.isStudent = newStudent->value();
    p.role = people.empty() ? "admin" : "user";   // перша анкета - адміністратор
    string password = newPassword->value();

    if (p.login == "" || password == "" || p.name == "" || p.surname == "") {
        say("Заповніть усі поля");
    } else if ((p.login + p.name + p.surname).find(';') != string::npos) {
        say("Символ ; використовувати не можна");   // він розділяє поля у файлі
    } else if (findLogin(p.login) != -1) {
        say("Такий логін вже є");
    } else if (p.age < 1 || p.age > 120) {
        say("Вік - число від 1 до 120");
    } else {
        p.hash = makeHash(p.login, password);
        people.push_back(p);
        saveFile();
        say("Анкету збережено");
        leaveForm();
    }
}

// ---------- створення вікна ----------

void title(const char* text) {
    Fl_Box* box = new Fl_Box(0, 15, 600, 30, text);
    box->labelfont(FL_HELVETICA_BOLD);
    box->labelsize(20);
}

// кнопка; action - функція, яка виконається після натискання
Fl_Button* button(int y, const char* text, Fl_Callback* action) {
    Fl_Button* b = new Fl_Button(200, y, 200, 32, text);
    b->callback(action);
    return b;
}

void makeWindow() {
    window = new Fl_Window(600, 420, "Анкетування");
    status = new Fl_Box(0, 380, 600, 30);
    status->labelcolor(FL_BLUE);

    loginPage = new Fl_Group(0, 0, 600, 375);
    title("Вхід");
    loginBox = new Fl_Input(200, 70, 200, 28, "Логін ");
    passwordBox = new Fl_Secret_Input(200, 108, 200, 28, "Пароль ");
    button(155, "Увійти", [](Fl_Widget*, void*) { enter(); });
    button(195, "Зареєструватися", [](Fl_Widget*, void*) { byAdmin = false; openForm(); });
    loginPage->end();

    formPage = new Fl_Group(0, 0, 600, 375);
    title("Нова анкета");
    newLogin = new Fl_Input(200, 55, 200, 28, "Логін ");
    newPassword = new Fl_Secret_Input(200, 91, 200, 28, "Пароль ");
    newName = new Fl_Input(200, 127, 200, 28, "Ім'я ");
    newSurname = new Fl_Input(200, 163, 200, 28, "Прізвище ");
    newAge = new Fl_Input(200, 199, 200, 28, "Вік ");
    newStudent = new Fl_Check_Button(200, 235, 200, 28, "Студент");
    button(280, "Зберегти", [](Fl_Widget*, void*) { savePerson(); });
    backButton = button(320, "Назад", [](Fl_Widget*, void*) { leaveForm(); });
    formPage->end();

    userPage = new Fl_Group(0, 0, 600, 375);
    title("Моя анкета");
    card = new Fl_Multiline_Output(150, 70, 300, 110);
    button(200, "Вийти", [](Fl_Widget*, void*) { say(""); openLogin(); });
    userPage->end();

    adminPage = new Fl_Group(0, 0, 600, 375);
    title("Усі анкети");
    searchBox = new Fl_Input(200, 55, 200, 28, "Пошук за ім'ям ");
    searchBox->when(FL_WHEN_CHANGED);   // шукаємо після кожної літери
    searchBox->callback([](Fl_Widget*, void*) { fillTable(); });
    static int widths[] = {100, 110, 130, 60, 80, 0};
    const char* names[] = {"Логін", "Ім'я", "Прізвище", "Вік", "Студент", "Статус"};
    int x = 30;
    for (int i = 0; i < 6; i++) {
        Fl_Box* header = new Fl_Box(x, 95, 100, 24, names[i]);
        header->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        header->labelfont(FL_HELVETICA_BOLD);
        x += widths[i];
    }
    table = new Fl_Browser(27, 120, 546, 150);
    table->column_widths(widths);
    table->format_char(0);   // показувати текст як є, без спеціальних символів
    button(285, "Додати користувача", [](Fl_Widget*, void*) { byAdmin = true; openForm(); });
    button(325, "Вийти", [](Fl_Widget*, void*) { say(""); openLogin(); });
    adminPage->end();

    window->end();
}

int main() {
    Fl::scheme("gtk+");
    makeWindow();
    if (!loadFile()) say("Файл " + DATA + " не знайдено, створено новий. Додайте адміністратора");
    if (people.empty()) openForm();
    else openLogin();
    window->show();
    return Fl::run();   // чекає на дії користувача, поки вікно відкрите
}
