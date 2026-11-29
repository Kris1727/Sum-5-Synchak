// ============================================================================
//  САМОСТІЙНА РОБОТА — ТЕМА 5 (Проєктування інформаційних систем для бізнесу)
//  Виконала: Синчак Христина
// ============================================================================

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <iomanip>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

void zagolovok(const string& text) {
    cout << "\n==================================================================\n";
    cout << text << "\n";
    cout << "==================================================================\n";
}

// ############################################################################
//                                   ТЕМА 5
// ############################################################################

// ----------------------------------------------------------------------------
// ТЕМА 5. ПРАКТИЧНЕ ЗАВДАННЯ 2
// Створіть діаграму класів для системи обліку замовлень у корпоративній ІС.
// (Саму діаграму у форматі PlantUML та пояснення дивіться в текстовому файлі.
//  Нижче — C++-реалізація цієї діаграми класів, яка показує зв’язки:
//   Клієнт 1—* Замовлення         (асоціація)
//   Замовлення 1—* Позиція        (композиція)
//   Позиція *—1 Товар             (асоціація)
//   Замовлення 1—0..1 Платіж      (композиція/залежність)
// ----------------------------------------------------------------------------
namespace t5_z2 {

class Klient {
private:
    int    id;
    string pib;
    string email;
public:
    Klient(int i, const string& p, const string& e) : id(i), pib(p), email(e) {}
    int    getId() const  { return id; }
    string getPib() const { return pib; }
};

class Tovar {
private:
    int    kod;
    string nazva;
    double cina;
    int    zalyshok;
public:
    Tovar(int k, const string& n, double c, int z) : kod(k), nazva(n), cina(c), zalyshok(z) {}
    string getNazva() const { return nazva; }
    double getCina() const  { return cina; }
    bool zarezervuvaty(int n) {
        if (n <= 0 || n > zalyshok) return false;
        zalyshok -= n;
        return true;
    }
    void povernutyNaSklad(int n) { if (n > 0) zalyshok += n; }
    int  getZalyshok() const { return zalyshok; }
};

class PozytsiyaZamovlennya {
private:
    Tovar* tovar;               // асоціація: позиція посилається на товар
    int    kilkist;
    double cinaPokupky;         // ціна на момент замовлення (фіксується!)
public:
    PozytsiyaZamovlennya(Tovar* t, int k) : tovar(t), kilkist(k), cinaPokupky(t->getCina()) {}
    double vartist() const { return cinaPokupky * kilkist; }
    Tovar* getTovar() const { return tovar; }
    int    getKilkist() const { return kilkist; }
};

class Platizh {
private:
    double suma;
    string status;              // "очікує", "оплачено", "повернено"
public:
    explicit Platizh(double s) : suma(s), status("очікує") {}
    void oplatyty() { if (status == "очікує") status = "оплачено"; }
    string getStatus() const { return status; }
    double getSuma() const { return suma; }
};

class Zamovlennya {
public:
    enum class Stan { Novyi, Pidtverdzheno, Oplacheno, Skasovano };
private:
    int    nomer;
    Klient* klient;                               // асоціація
    vector<PozytsiyaZamovlennya> pozytsii;        // композиція: позиції живуть разом із замовленням
    Stan   stan;
    unique_ptr<Platizh> platizh;                  // композиція: платіж належить замовленню
public:
    Zamovlennya(int n, Klient* k) : nomer(n), klient(k), stan(Stan::Novyi) {}

    bool dodatyPozytsiyu(Tovar* t, int k) {
        if (stan != Stan::Novyi) return false;    // бізнес-правило: змінювати можна лише нове
        if (!t->zarezervuvaty(k)) return false;   // перевірка залишку
        pozytsii.emplace_back(t, k);
        return true;
    }
    double suma() const {
        double s = 0;
        for (const auto& p : pozytsii) s += p.vartist();
        return s;
    }
    bool pidtverdyty() {
        if (stan != Stan::Novyi || pozytsii.empty()) return false;
        stan = Stan::Pidtverdzheno;
        platizh = make_unique<Platizh>(suma());
        return true;
    }
    bool oplatyty() {
        if (stan != Stan::Pidtverdzheno) return false;   // правило: оплата лише після підтвердження
        platizh->oplatyty();
        stan = Stan::Oplacheno;
        return true;
    }
    bool skasuvaty() {
        if (stan == Stan::Oplacheno || stan == Stan::Skasovano) return false;
        for (auto& p : pozytsii) p.getTovar()->povernutyNaSklad(p.getKilkist());
        stan = Stan::Skasovano;
        return true;
    }
    string nazvaStanu() const {
        switch (stan) {
            case Stan::Novyi:         return "Нове";
            case Stan::Pidtverdzheno: return "Підтверджено";
            case Stan::Oplacheno:     return "Оплачено";
            default:                  return "Скасовано";
        }
    }
    void print() const {
        cout << "Замовлення №" << nomer << " (клієнт: " << klient->getPib()
             << "), стан: " << nazvaStanu() << ", сума: " << suma() << " грн" << endl;
    }
};

void run() {
    zagolovok("ТЕМА 5, ЗАВДАННЯ 2 — модель обліку замовлень (за діаграмою класів)");
    Klient k(1, "Бойко Андрій", "boyko@example.com");
    Tovar laptop(1, "Ноутбук", 25000, 3);
    Tovar mouse(2, "Миша", 450, 10);

    Zamovlennya z(5001, &k);
    cout << "Додати 2 ноутбуки:  " << (z.dodatyPozytsiyu(&laptop, 2) ? "так" : "ні") << endl;
    cout << "Додати 5 ноутбуків: " << (z.dodatyPozytsiyu(&laptop, 5) ? "так" : "ні (недостатньо на складі)") << endl;
    z.dodatyPozytsiyu(&mouse, 2);
    z.print();
    cout << "Оплата до підтвердження: " << (z.oplatyty() ? "успішно" : "заборонено правилом") << endl;
    z.pidtverdyty();
    z.print();
    cout << "Оплата після підтвердження: " << (z.oplatyty() ? "успішно" : "заборонено") << endl;
    z.print();
    cout << "Скасування оплаченого: " << (z.skasuvaty() ? "так" : "заборонено") << endl;
    cout << "Залишок ноутбуків на складі: " << laptop.getZalyshok() << endl;
}
} // namespace t5_z2

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    t5_z2::run();
    return 0;
}
