#include <algorithm>
#include <iostream>
#include <conio.h>
#include <utility>
#include <vector>
#include <chrono>
#include <thread>
#include <ctime>
#include <fstream>

using namespace std;
using namespace chrono;
using namespace this_thread;

#ifdef _WIN32
#define CLEAN system("cls")
#else
#define CLEAN system("clear")
#endif
#define BACK goto INIZIO
#define END goto FINE;
#define EXIT cout << "Scrivi - per uscire" << endl
#define SALVATAGGIO "save.txt"

string repeat(const string& str, const int count) {
    string out;
    for (int i = 0; i < count; i++) {
        out += str;
    }
    return out;
}
namespace Gioco {

    //   ======<   COSTANTI   >======   //

    constexpr int WIDTH = 80;
    constexpr int HEIGHT = 20;
    constexpr int N_FRUTTA = 10;
    constexpr float VERTICAL_MULTIPLIER = 0.5f;

    enum direzioni {
        STOP = 0,
        UP,
        DOWN,
        LEFT,
        RIGHT
    };

    enum difficolta {
        FACILE,
        MEDIO,
        DIFFICILE
    };

    int GetFrameRate(const difficolta diff) {
        if (diff == FACILE) return 10;
        if (diff == MEDIO) return 15;
        return 18;
    }

    //   ======<   VARIABILI   >======   //
    bool GameOver = false;

    class partita {
        // PLAYER
        string player;
        int score = 1;
        bool gameOver = false;
        int maxScore = 1;
        // FRUTTA
        int fruttaX[N_FRUTTA]{};
        int fruttaY[N_FRUTTA]{};
        // SNAKE
        int x{}, y{};
        int tailX[WIDTH*HEIGHT]{};
        int tailY[WIDTH*HEIGHT]{};
        int* tailLength = &score;
        // MOVIMENTO
        direzioni dir = STOP;

        //   ======<   FUNZIONI PRIVATE   >======   //
        const int MAX_TRIES_SPAWN = 100;

        void CreaFrutto(const int index) {
            int i = -1;
            do {
                i++;
                fruttaX[index] = rand() % WIDTH;
                fruttaY[index] = rand() % HEIGHT;
                if (i >= MAX_TRIES_SPAWN) {fruttaX[index] = -1; fruttaY[index] = 0;}
            } while (isOccupata(fruttaX[index], fruttaY[index]));
        }

        bool isCoda(const int X, const int Y) {
            for (int i = 0; i < score; i++)
                if (X == tailX[i] && Y == tailY[i]) return true;
            return false;
        }

        bool isOccupata(const int X, const int Y) {
            if (X == x && Y == y) return true;
            return isCoda(X, Y);
        }

        [[nodiscard]] bool isFrutto(const int X, const int Y) const {
            for (int i = 0; i < N_FRUTTA; i++) {
                if (fruttaX[i] == X && fruttaY[i] == Y) return true;
            }
            return false;
        }

        void StartGame() {
            score = 0;
            dir = STOP;
            x = WIDTH / 2;
            y = HEIGHT / 2;
            for (int i = 0; i < N_FRUTTA; i++) CreaFrutto(i);
        }

        void StopGame() {
            gameOver = true;
            CLEAN;
            cout << "GAME OVER!" << endl;
            cout << "Il tuo punteggio e': " << score << endl;
            cout << "Record: " << maxScore << endl;
            if (maxScore == 0) cout << "Stai impostando il tuo primo record!" << endl;
            else cout << "Percentuale del record precedente: " << 100*score/maxScore << "%" << endl;
            if (score >= maxScore) { maxScore = score; cout << "-----{  NUOVO RECORD!  }-----" << endl;}
            EXIT;
            sleep_for(seconds(2));
            while (true) if (_getche() == '-') return;
        }

        //   ======<   FUNZIONI PUBBLICHE   >======   //

        public:
        partita(const int MaxScore, string Player) :maxScore(MaxScore), player(std::move(Player)) {
            StartGame();
        }
        ~partita() = default;

        [[nodiscard]] int isGameOver() const {return gameOver ? score : -1;}

        [[nodiscard]] float GetMultiplier() const {return dir == LEFT || dir == RIGHT ? VERTICAL_MULTIPLIER : 1.2f;}

        void RenderGame() {
            CLEAN;                                                          // PULIZIA SCHERMO

            string vista =  repeat("-", WIDTH + 2) + "\n";      // BARRA SUPERIORE

            for (int Y = HEIGHT - 1; Y >= 0; Y--) {
                vista += "|";                                               // PARETE SINISTRA
                for (int X = 0; X < WIDTH; X++) {
                    bool isSnakeHead = X == x && Y == y;
                    if ( isSnakeHead ) vista += "O";                        // TESTA
                    else if (isCoda(X, Y)) vista += "o";                    // CORPO
                    else if (isFrutto(X, Y)) vista += "#";                  // FRUTTA
                    else vista += " ";
                }
            vista += "|\n";                                                 // PARETE DESTRA
            }
            cout << vista;                                                  // RENDERIZZA LA VISTA

            cout << repeat("-", WIDTH + 2);                     // BARRA INFERIORE
            const int RIGHE_VUOTE = 0 /*<DO-NOT-TOUCH>*/+ 1/*<DO-NOT-TOUCH\>*/;
            cout << repeat("\n", RIGHE_VUOTE);                        // TRE RIGHE VUOTE
            cout << "Giocatore: " << player << endl                         // DATI PARTITA
            << "Score: " << score << repeat(" ", WIDTH/2) << "MaxScore: " << maxScore << endl;
        }

        void UpdateGame() {
            for (int i = *tailLength; i > 0; i--) {                          // SPOSTAMENTO DEL CORPO
                tailX[i] = tailX[i - 1]; tailY[i] = tailY[i - 1];
            }
            tailX[0] = x; tailY[0] = y;                                     // SPOSTAMENTO DEL CORPO (SEZIONE 0)

            switch (dir) {                                                  // SPOSTAMENTO DELLA TESTA
                case UP:
                    y++;
                    break;
                case DOWN:
                    y--;
                    break;
                case RIGHT:
                    x++;
                    break;
                case LEFT:
                    x--;
                    break;
                default:
                    break;
            }

            // -----{ COLLISIONI }-----
            if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) StopGame();    // CONTROLLA COLLISIONI CON I MURI
            if (isCoda(x, y)) StopGame();                                   // CONTROLLA COLLISIONI CON LA CODA

            // -----{ PUNTEGGIO++ }-----
            int num_frutto = -1;
            for (int i = 0; i < N_FRUTTA; i++)                              // CONTROLLA SE MANGIARE
                if (fruttaX[i] == x && fruttaY[i] == y) num_frutto = i;

            if (num_frutto == -1) return;                                   // SE NON MANGIA FINISCI UPDATE
            score++;                                                        // AUMENTA PUNTEGGIO
            CreaFrutto(num_frutto);                                         // CREA UN NUOVO FRUTTO
        }

        void GetInput() {
            if (!_kbhit()) return;                                          // SE NESSUN INPUT IGNORA

            switch (_getche()) {                                            // IMPOSTA LA NUOVA DIREZIONE
                case 'w':
                    if (dir == DOWN) break;
                    dir = UP;
                    break;
                case 's':
                    if (dir == UP) break;
                    dir = DOWN;
                    break;
                case 'd':
                    if (dir == LEFT) break;
                    dir = RIGHT;
                    break;
                case 'a':
                    if (dir == RIGHT) break;
                    dir = LEFT;
                    break;
                case 'x':
                    gameOver = true;
                    break;
                default:
                    break;
            }
        }
    };

    class giocatore {
        int MaxScore[3] = {0, 0, 0};
        string nome;
        int frameRate = 15;
        int frameTime = 66;
        difficolta Diff = MEDIO;
        int multiplier = 1;

        static int GetDiffIndex(const difficolta d) {return d == FACILE ? 0 : d == MEDIO ? 1 : 2;}

        int Tick(partita& gioco) const {                                          // CICLO DI GIOCO STANDARD
            gioco.GetInput();
            gioco.UpdateGame();
            gioco.RenderGame();
            sleep_for(milliseconds(frameTime)*gioco.GetMultiplier());
            return gioco.isGameOver();
        }

        public:
        explicit giocatore(const string &name) {nome = name;}
        ~giocatore() = default;

        [[nodiscard]] string GetNome() const {return nome;}
        void setNome(const string &name) {nome = name;}
        [[nodiscard]] difficolta GetDifficoltà() const {return Diff;}

        void RenderPartita() {
            int score = -1;
            partita Game = partita(MaxScore[GetDiffIndex(Diff)], nome);
            while (score == -1) score = Tick(Game);
            if (score > MaxScore[GetDiffIndex(Diff)]) MaxScore[GetDiffIndex(Diff)]= score;
        }

        void CambiaDifficolta(difficolta diff) {
            Diff = diff;
            frameRate = GetFrameRate(diff);
            frameTime = 1000/frameRate;
        }

        string GetObject() {
            ostringstream oss;
            oss << nome << ",";
            for (int i : MaxScore) {
                oss << setw(3) << setfill('0') << i;
            }
            return oss.str();
        }


        bool SetObject( const string& grezzo ) {
            istringstream iss(grezzo);

            // Modificato: Legge il nome fino alla virgola
            if (!getline(iss, nome, ',')) {
                return false;
            }

            string scoresStr;
            // Modificato: Legge il resto della riga contenente i punteggi
            if (!(iss >> scoresStr) || scoresStr.length() != 9) {
                return false;
            }

            for (int i = 0; i < 3; i++) {
                try {
                    MaxScore[i] = stoi(scoresStr.substr(i * 3, 3));
                } catch (...) { return false; }
            }

            return true;
        }
    };
}

using namespace Gioco;

namespace Schermate {
    void ShowPlayerBase(const vector<giocatore>* playerBase, const int* index) {
        const vector<giocatore> copy = *playerBase;
        cout << "Ciao, con che utente vuoi giocare?" << endl;
        for (int i = *index*9; i < playerBase->size() && i < *index*9+9; i++) {
            cout << i << ": " << (copy[i]).GetNome() << endl;
        }
        cout << endl;
        if (*index > 0) cout << "<: indietro" << endl;
        if (*index*9+9 < playerBase->size()) cout << ">: avanti";
        cout  << "n: CREA UN NUOVO GIOCATORE" << endl;
        cout << "s: cerca per nome" << endl;
    }

    bool SelezioneDifficoltà(giocatore* user) {
        CLEAN;
        EXIT;
        cout << "Difficolta':\n1: Facile\n2: Medio\n3: Difficile" << endl;
        switch (_getche()) {
            case '1':
                user->CambiaDifficolta(FACILE);
                CLEAN;
                return true;
            case '2':
                user->CambiaDifficolta(MEDIO);
                CLEAN;
                return true;
            case '3':
                user->CambiaDifficolta(DIFFICILE);
                CLEAN;
                return true;
            default:
                return false;
        }
    }

    bool CambioNome(giocatore* user) {
        CLEAN;
        EXIT;
        cout << "Nuovo nome: ";
        string nome;
        cin >> nome;
        if (nome == "-") return true;
        user->setNome(nome);
        return false;
    }

    void SchermataGiocatore(giocatore* user, vector<giocatore>* playerBase) {
        CLEAN;
        INIZIO:
        const string diff = user->GetDifficoltà() == FACILE ? "facile" :
            user->GetDifficoltà() == MEDIO ? "medio" : "difficile";
        constexpr int N_OPERAZIONI = 5;
        const string operazioni[N_OPERAZIONI] = {
            "Gioca",                                                     // 0
            "Cambia difficolta', attuale: " + diff,                          // 1
            "Cambia nome",                                               // 2
            "Cancella utente",                                           // 3
            "Annulla"                                                    // 4
        };
        cout << "Scegli operazione:" << endl;
        for (int i = 0; i < N_OPERAZIONI; i++) cout << i << ": " << operazioni[i] << endl;
        string utility;
        bool goBack = false;
        switch (_getche()) {
            case '0':
                CLEAN;
                user->RenderPartita();
                break;
            case '1':
                goBack = SelezioneDifficoltà(user);
                break;
            case '2':
                goBack = CambioNome(user);
                break;
            case '3':
                CLEAN;
                cout << "Confermi di voler cancellare il tuo giocatore? (y): ";
                switch (_getche()) {
                    case 'y':
                        goto CONFIRM;
                    case 'Y':
                        goto CONFIRM;
                    default:
                        ;
                }
                cout << endl;
                break;
                CONFIRM:
                for (auto it = playerBase->begin(); it != playerBase->end(); ++it) {
                    if (it->GetNome() == user->GetNome()) {
                        playerBase->erase(it);
                        goBack = true;
                        break;
                    }
                }
                break;
            default:
                break;
        }
        if (goBack) BACK;
    }

    void SchermataCreazioneGiocatore(vector<giocatore>* playerBase) {
        CLEAN;
        EXIT;
        cout << "Inserisci il nome per il nuovo giocatore: ";
        string nome;
        cin >> nome;
        if (nome == "-") return;
        playerBase->emplace_back(nome);
    }

    void CercaGiocatore(int* selezione, vector<giocatore>* playerBase) {
        CLEAN;
        EXIT;
        cout << "Inserire il nome dell'utente da cercare" << endl;
        string substr;
        cin >> substr;
        vector<giocatore> filtrati;
        for (const giocatore& player : *playerBase)
            if (player.GetNome().find(substr) != string::npos) filtrati.emplace_back(player);
        for (int j = 0; j < filtrati.size(); j++)
            cout << j << ": " << filtrati[j].GetNome() << endl;
        cin >> substr;
        int ind;
        if (substr == "-") return;
        try {
            ind = stoi(substr);
        } catch (...) {return;}
        if (*selezione >= filtrati.size()) *selezione = -1;
        else SchermataGiocatore(&filtrati[ind], playerBase);
    }
}

using namespace Schermate;

int main() {
    srand(time(nullptr));
    vector<giocatore> playerBase;
    playerBase.emplace_back("Ospite");

    int selezione = 0;
    INIZIO:
    CLEAN;

    ifstream input(SALVATAGGIO);
    vector<giocatore> tempBase; // Vettore temporaneo per il caricamento
    if (input.is_open()) {
        string line;
        while (getline(input, line)) {
            giocatore player("");
            if (player.SetObject(line)) {
                tempBase.push_back(player);
            } else {
                cout << "Errore nel caricamento di un giocatore. Dati errati." << endl;
            }
        }
        input.close();
    }

    if (!tempBase.empty()) {
        playerBase = tempBase;
        cout << "Caricamento riuscito! " << tempBase.size()
            << " giocatori caricati." << endl;
    } else {
        cout << "Nessun salvataggio trovato o valido. Creazione nuovo profilo." << endl;
        playerBase.emplace_back("Ospite");
    }


    sleep_for(seconds(1));
    CLEAN;

    EXIT;
    int i = 0;
    ShowPlayerBase(&playerBase, &i);
    switch (_getche()) {
        case '0':
            selezione = 9*i;
            break;
        case '1':
            selezione = 9*i + 1;
            break;
        case '2':
            selezione = 9*i + 2;
            break;
        case '3':
            selezione = 9*i + 3;
            break;
        case '4':
            selezione = 9*i + 4;
            break;
        case '5':
            selezione = 9*i + 5;
            break;
        case '6':
            selezione = 9*i + 6;
            break;
        case '7':
            selezione = 9*i + 7;
            break;
        case '8':
            selezione = 9*i + 8;
            break;
        case '9':
            selezione = 9*i + 9;
            break;
        case '<':
            if (i > 0) i++;
            break;
        case '>':
            if (i < playerBase.size()/9) i++;
            break;
        case 'n':
            SchermataCreazioneGiocatore(&playerBase);
            END;
        case 'N':
            SchermataCreazioneGiocatore(&playerBase);
            END;
        case 'p':
            CercaGiocatore(&selezione, &playerBase);
            END;
        case 'P':
            CercaGiocatore(&selezione, &playerBase);
            END;
        case '-':
            return 0;
        default:
            ;
    }
    if (selezione < playerBase.size()) SchermataGiocatore(&playerBase[selezione], &playerBase);
    else  if (selezione == playerBase.size()) SchermataCreazioneGiocatore(&playerBase);
    FINE:

    CLEAN;
    if (ofstream output(SALVATAGGIO); output.is_open()) {
        for (auto& player : playerBase) {
            output << player.GetObject() << "\n";
        }
        output.close();
        cout << "Salvataggio riuscito! " << playerBase.size()
             << " giocatori salvati." << endl;
    } else {
        cout << "Errore nella creazione del file di salvataggio!" << endl;
        cout << "Impossibile aprire: " << SALVATAGGIO << endl;
    }
    sleep_for(milliseconds(500));

    BACK;
}