#include <cctype>
#include <iostream>
#include <memory>
#include <string>
#include "GameO.h"
#include "Network.h"
using namespace std;

// Shows a prompt and returns the typed line.
string ask(const string& text) {
    cout << text;
    string line;
    if (!getline(cin, line)) throw runtime_error("Input closed.");
    return line;
}

string askName(const string& label) {
    string name = ask(label + " name: ");
    return name.empty() ? label : name;
}

// Asks for a number in [low, high], repeating until valid.
int askNumber(const string& text, int low, int high, int defaultValue = -1) {
    while (true) {
        string line = ask(text);
        if (line.empty() && defaultValue != -1) return defaultValue;
        try {
            int value = stoi(line);
            if (value >= low && value <= high) return value;
        } catch (const exception&) {
            // not a number; fall through to the message below
        }
        cout << "Please enter a number from " << low << " to " << high << ".\n";
    }
}

int readMenuChoice() {
    cout << "\n=== Don't Look Where I Point ===\n"
         << "1. Classic mode (one keyboard)\n"
         << "2. Fast mode (one keyboard)\n"
         << "3. HP mode (one keyboard)\n"
         << "4. Host an online game\n"
         << "5. Join an online game\n"
         << "0. Quit\n";
    return askNumber("Choose: ", 0, 5);
}

// One pointer type, three possible game modes (polymorphism).
unique_ptr<Game> makeGame(int mode, const string& n1, const string& n2) {
    switch (mode) {
        case 1:  return make_unique<ClassicGame>(n1, n2);
        case 2:  return make_unique<FastGame>(n1, n2);
        default: return make_unique<HPGame>(n1, n2);
    }
}

// Player 1 plays on this console; player 2 connects from another computer.
void hostOnlineGame() {
    int mode = askNumber("Mode (1 = Classic, 2 = Fast, 3 = HP): ", 1, 3);
    string hostName = askName("Player 1");
    int port = askNumber("Port (Enter for 5000): ", 1024, 65535, 5000);

    cout << "Waiting for your opponent to join on port " << port
         << " (they need your IP address; on Windows run 'ipconfig')...\n";
    SocketIO remote(acceptClient(port));

    remote.send("Connected! Enter your name: ");
    string guestName = remote.readLine();
    if (guestName.empty()) guestName = "Player 2";
    cout << guestName << " joined. Starting the game!\n";

    ConsoleIO console;
    unique_ptr<Game> game = makeGame(mode, hostName, guestName);
    game->setPlayerIO(console, remote);
    game->run();
}

void joinOnlineGame() {
    string host = ask("Host IP address (Enter for 127.0.0.1): ");
    if (host.empty()) host = "127.0.0.1";
    int port = askNumber("Port (Enter for 5000): ", 1024, 65535, 5000);
    runClient(host, port);
}

int main() {
    string again;
    do {
        try {
            int choice = readMenuChoice();
            if (choice == 0) break;

            if (choice == 4) {
                hostOnlineGame();
            } else if (choice == 5) {
                joinOnlineGame();
            } else {
                string n1 = askName("Player 1");
                string n2 = askName("Player 2");
                makeGame(choice, n1, n2)->run();
            }
        } catch (const exception& e) {
            cout << "Game stopped: " << e.what() << "\n";
            break;
        }
        cout << "\nPlay again? (y/n): ";
        if (!getline(cin, again)) break;
    } while (!again.empty() && tolower(static_cast<unsigned char>(again[0])) == 'y');

    cout << "Thanks for playing!\n";
    return 0;
}