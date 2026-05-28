#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <ctime>
#include <chrono>
#include <random>
#include <iomanip>
#include <filesystem>
#include <clocale>
#if defined(_WIN32)
#include <windows.h>
#endif
#include <cstdlib>

using namespace std;

const string ACCOUNTS_FILE = "accounts.txt";
const string CHAT_FILE = "chat.log";

struct Player {
    int hp = 100;
    int max_hp = 100;
    int gold = 10;
    int potions = 2;
    int level = 1;
    int xp = 0;
};

struct Account {
    string username;
    string passhash; 
    Player player;
};

struct Enemy {
    string name;
    int hp;
    int atk;
    int gold;
    int xp;
};

vector<Enemy> enemies = {
    {"Rat", 20, 5, 3, 5},
    {"Bandit", 35, 8, 8, 12},
    {"Skeleton", 50, 12, 15, 20},
    {"Wolf", 40, 10, 10, 14}
};

string now_timestamp() {
    auto t = chrono::system_clock::to_time_t(chrono::system_clock::now());
    tm bt;
#if defined(_WIN32)
    localtime_s(&bt, &t);
#else
    localtime_r(&t, &bt);
#endif
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &bt);
    return string(buf);
}

string simple_hash(const string &s) {
    size_t h = std::hash<string>{}(s);
    stringstream ss;
    ss << hex << h;
    return ss.str();
}

string make_salt() {
    auto t = chrono::high_resolution_clock::now().time_since_epoch().count();
    static mt19937_64 rng((unsigned)chrono::system_clock::now().time_since_epoch().count());
    uniform_int_distribution<int> d(0, 0x7fffffff);
    string s = to_string(t) + ":" + to_string(d(rng));
    return simple_hash(s).substr(0, 8);
}

map<string, Account> load_accounts() {
    map<string, Account> res;
    ifstream f(ACCOUNTS_FILE);
    if (!f.is_open()) return res;
    string line;
    while (getline(f, line)) {
        if (line.empty()) continue;
        vector<string> parts;
        string part;
        stringstream ss(line);
        while (getline(ss, part, '|')) parts.push_back(part);
        if (parts.size() >= 8) {
            Account a;
            a.username = parts[0];
            a.passhash = parts[1];
            a.player.hp = stoi(parts[2]);
            a.player.max_hp = stoi(parts[3]);
            a.player.gold = stoi(parts[4]);
            a.player.level = stoi(parts[5]);
            a.player.xp = stoi(parts[6]);
            a.player.potions = stoi(parts[7]);
            res[a.username] = a;
        }
    }
    return res;
}

void save_accounts(const map<string, Account> &accs) {
    ofstream f(ACCOUNTS_FILE, ios::trunc);
    for (const auto &kv : accs) {
        const Account &a = kv.second;
        f << a.username << "|" << a.passhash << "|"
          << a.player.hp << "|" << a.player.max_hp << "|"
          << a.player.gold << "|" << a.player.level << "|"
          << a.player.xp << "|" << a.player.potions << "\n";
    }
}

void append_chat(const string &username, const string &message) {
    ofstream f(CHAT_FILE, ios::app);
    f << now_timestamp() << " | " << username << ": " << message << "\n";
}

vector<string> read_chat(int last_n = 50) {
    vector<string> lines;
    ifstream f(CHAT_FILE);
    if (!f.is_open()) return lines;
    string line;
    while (getline(f, line)) {
        if (!line.empty()) lines.push_back(line);
    }
    if ((int)lines.size() <= last_n) return lines;
    vector<string> tail(lines.end() - last_n, lines.end());
    return tail;
}

void level_up(Player &p) {
    int need = p.level * 30;
    while (p.xp >= need) {
        p.xp -= need;
        p.level += 1;
        p.max_hp += 10;
        p.hp = p.max_hp;
        cout << "You leveled up to " << p.level << "! HP restored and increased." << endl;
        need = p.level * 30;
    }
}

bool encounter_enemy(Player &player) {
    static mt19937 rng((unsigned)chrono::system_clock::now().time_since_epoch().count());
    uniform_int_distribution<int> di(0, (int)enemies.size() - 1);
    Enemy e = enemies[di(rng)];
    cout << "Attacked by " << e.name << " (HP " << e.hp << ", ATK " << e.atk << ")" << endl;
    while (e.hp > 0 && player.hp > 0) {
        cout << "Your HP: " << player.hp << "/" << player.max_hp << endl;
        cout << "1) Attack  2) Use potion  3) Run" << endl;
        string cmd; cout << "> "; if (!getline(cin, cmd)) return true;
        if (cmd == "1") {
            uniform_int_distribution<int> dmgr(6 + (player.level - 1) * 2, 12 + (player.level - 1) * 2);
            int dmg = dmgr(rng);
            e.hp -= dmg;
            cout << "You dealt " << dmg << " damage. Enemy remaining: " << max(0, e.hp) << endl;
        } else if (cmd == "2") {
            if (player.potions > 0) {
                player.potions -= 1;
                int heal = 30;
                player.hp = min(player.max_hp, player.hp + heal);
                cout << "You used a potion and restored " << heal << " HP." << endl;
            } else {
                cout << "No potions." << endl; continue;
            }
        } else if (cmd == "3") {
            uniform_real_distribution<double> fr(0.0, 1.0);
            if (fr(rng) < 0.6) { cout << "You escaped successfully." << endl; return false; }
            else cout << "Failed to escape!" << endl;
        } else {
            cout << "Неизвестная команда" << endl; continue;
        }
        if (e.hp <= 0) {
            cout << "You defeated " << e.name << "!" << endl;
            player.gold += e.gold;
            player.xp += e.xp;
            cout << "Loot: " << e.gold << " gold, +" << e.xp << " XP" << endl;
            level_up(player);
            uniform_real_distribution<double> fr(0.0, 1.0);
            if (fr(rng) < 0.4) { player.potions += 1; cout << "You found a potion!" << endl; }
            return true;
        }
        uniform_int_distribution<int> ed(e.atk > 3 ? e.atk-2 : 1, e.atk+3);
        int edmg = ed(rng);
        player.hp -= edmg;
        cout << e.name << " deals " << edmg << " damage to you." << endl;
        if (player.hp <= 0) { cout << "You were defeated..." << endl; return true; }
    }
    return true;
}

void show_status(const Player &p) {
    cout << "--- Status ---" << endl;
    cout << "Level: " << p.level << "  XP: " << p.xp << endl;
    cout << "HP: " << p.hp << "/" << p.max_hp << "  Gold: " << p.gold << endl;
    cout << "Potions: " << p.potions << endl;
}

void shop(Player &p) {
    cout << "Shop: 1) Potion (5 gold)  2) Exit" << endl;
    string cmd; cout << "> "; if (!getline(cin, cmd)) return;
        if (cmd == "1") {
        if (p.gold >= 5) { p.gold -= 5; p.potions += 1; cout << "Potion purchased." << endl; }
        else cout << "Not enough gold." << endl;
    }
}

void chat_loop(const string &username) {
    while (true) {
        cout << "\n--- Chat ---" << endl;
        cout << "1) View history  2) Send message  3) Exit" << endl;
        string cmd; cout << "> "; if (!getline(cin, cmd)) return;
        if (cmd == "1") {
            auto lines = read_chat(50);
            if (lines.empty()) cout << "(empty)" << endl;
            else for (auto &l : lines) cout << l << endl;
        } else if (cmd == "2") {
            string name = username.empty() ? "Anonymous" : username;
            cout << "Message: "; string msg; if (!getline(cin, msg)) return; if (!msg.empty()) { append_chat(name, msg); cout << "Sent" << endl; }
        } else if (cmd == "3") break;
    }
}

void player_menu(const string &username, Player &player, map<string, Account> &accounts) {
    while (true) {
        cout << "\n--- Main Menu ---" << endl;
        cout << "1) Explore (random encounter)" << endl;
        cout << "2) Status / Inventory" << endl;
        cout << "3) Shop" << endl;
        cout << "4) Chat" << endl;
        cout << "5) Save and exit" << endl;
        cout << "6) Exit without saving" << endl;
        string cmd; cout << "> "; if (!getline(cin, cmd)) break;
        if (cmd == "1") {
            encounter_enemy(player);
            if (player.hp <= 0) {
                cout << "A local healer revives you, you lose half of your gold." << endl;
                int lost = player.gold/2; player.gold -= lost; player.hp = player.max_hp;
            }
        } else if (cmd == "2") show_status(player);
        else if (cmd == "3") shop(player);
        else if (cmd == "4") chat_loop(username);
        else if (cmd == "5") {
            if (!username.empty()) {
                accounts[username].player = player;
                save_accounts(accounts);
                cout << "Saved. Goodbye." << endl;
            } else cout << "Гостевой режим: сохранение недоступно." << endl;
            break;
        } else if (cmd == "6") { cout << "Выход без сохранения." << endl; break; }
    }
}

void do_register() {
    auto accounts = load_accounts();
    cout << "--- Registration ---" << endl;
    string username;
    while (true) {
        cout << "Username: "; if (!getline(cin, username)) return;
        if (username.empty()) { cout << "Username cannot be empty" << endl; continue; }
        if (accounts.find(username) != accounts.end()) { cout << "User already exists" << endl; continue; }
        break;
    }
    string pwd, pwd2;
    while (true) {
        cout << "Password: "; if (!getline(cin, pwd)) return;
        if ((int)pwd.size() < 3) { cout << "Password too short (min 3 chars)" << endl; continue; }
        cout << "Repeat password: "; if (!getline(cin, pwd2)) return;
        if (pwd != pwd2) { cout << "Passwords do not match" << endl; continue; }
        break;
    }
    string salt = make_salt();
    Account a; a.username = username; a.passhash = simple_hash(salt + pwd); a.player = Player();
    accounts[username] = a;
    save_accounts(accounts);
    cout << "Registration successful, you can log in." << endl;
}

pair<string, map<string, Account>> do_login() {
    auto accounts = load_accounts();
    cout << "--- Login ---" << endl;
    string username; cout << "Username: "; if (!getline(cin, username)) return {"", accounts};
    if (accounts.find(username) == accounts.end()) { cout << "User not found" << endl; return {"", accounts}; }
    string pwd; cout << "Password: "; if (!getline(cin, pwd)) return {"", accounts};
    string ph = accounts[username].passhash;
    if (ph != simple_hash(pwd) && ph != simple_hash(string(pwd))) {
        if (simple_hash(pwd) != ph) { cout << "Неверный пароль" << endl; return {"", accounts}; }
    }
    cout << "Login successful" << endl;
    return {username, accounts};
}

int main(int argc, char** argv) {
    setlocale(LC_ALL, "");
#if defined(_WIN32)
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    system("chcp 65001 > nul");
    char buf[MAX_PATH];
    if (GetModuleFileNameA(NULL, buf, MAX_PATH) > 0) {
        try {
            std::filesystem::path p(buf);
            std::filesystem::current_path(p.parent_path());
        } catch(...) {}
    }
#else
    if (argc > 0) {
        try { std::filesystem::path p(argv[0]); std::filesystem::current_path(p.parent_path()); } catch(...) {}
    }
#endif
    cout << "Console RPG. Files: " << ACCOUNTS_FILE << ", " << CHAT_FILE << endl;
    { ofstream f1(ACCOUNTS_FILE, ios::app); ofstream f2(CHAT_FILE, ios::app); }

    while (true) {
        cout << "\n--- Menu ---" << endl;
        cout << "1) Login" << endl;
        cout << "2) Register" << endl;
        cout << "3) Play as Guest" << endl;
        cout << "4) Open chat" << endl;
        cout << "5) View chat (last 50 messages)" << endl;
        cout << "0) Exit" << endl;
        string cmd; cout << "> "; if (!getline(cin, cmd)) break;
        if (cmd == "1") {
            auto pr = do_login();
            string username = pr.first; auto accounts = pr.second;
            if (!username.empty()) {
                Player p = accounts[username].player;
                player_menu(username, p, accounts);
            }
        } else if (cmd == "2") do_register();
        else if (cmd == "3") { cout << "Playing as Guest. Progress will not be saved." << endl; Player p; map<string, Account> dummy; player_menu("", p, dummy); }
        else if (cmd == "4") { cout << "Open chat (you can send messages)." << endl; chat_loop(""); }
        else if (cmd == "5") { for (auto &l : read_chat(50)) cout << l << endl; }
        else if (cmd == "0") { cout << "Bye" << endl; break; }
        else cout << "Invalid command" << endl;
    }
    return 0;
}
