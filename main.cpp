// COMPILER AVEC : g++ -o jeu main.cpp -lgdi32

#include <windows.h>
#include <profileapi.h>
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>
#include <windowsx.h>
#include <string>

// Fenêtre
HWND hWnd;

// Position dans la fenêtre
struct Position {
    float x;
    float y;
};

// Vélocité (déplacement vers chaque axe)
struct Velocity {
    float vx;
    float vy;
};

// Longueur et largeur des bonhommes
struct Size {
    float length;
    float height;
};

// Valeurs Big Five (à améliorer ultérieurement avec les facettes)
struct Personality {
    float open;
    float cons;
    float extr;
    float agre;
    float nevr;
};

// Valeurs dynamiques associées à la personnalité et aux stimulis externes
struct Mood {
    float soci;
};

// Activités faisables par les bonhommes
struct Activity{
    bool talk;
};

// Liste des besoins vitaux des bonhommes
struct Needs{
    float energy;
};

// Initialisations des structures
std::vector<Position> positions;
std::vector<Velocity> velocities;
std::vector<Size> sizes;
std::vector<Personality> personalities;
std::vector<Mood> moods;
std::vector<Position> foodPositions;
std::vector<Needs> needs;

std::mt19937 rng(std::random_device{}());
std::normal_distribution<float> random_vx(0.0f, 40.0f);
std::normal_distribution<float> random_vy(0.0f, 40.0f);
std::uniform_real_distribution<float> random_positive_negative_percent(-1.0f, 1.0f);

// Variables globales
int selected = -1;  // NPC sélectionné par un clic, -1 si aucun
HPEN pen = CreatePen(PS_SOLID, 3, RGB(255, 0, 0));
HBRUSH brush = CreateSolidBrush(RGB(0,255,0));

// Pré-initialisation de méthodes (C++ a un lecture séquentielle du code lors de la compilation)
void UpdateMovement(float delta);
void AddNPC(Position pos, Velocity vel, Size size, Personality pers, Mood mood, Needs needs);
int FindNPCAt(int lclick_X, int lclick_Y);
void ManualPathfinding(int selected, float dest_x, float dest_y);
void UpdatePathfinding(float delta);
void SociabilityChange(int i, float delta);
int FindClosest(int i);
int FindClosestFood(int i);
void Wander(int i, float delta);
void UpdateNeeds(float delta);
bool Touches(int i, int j);


// // // // // //
//   WINDOWS   //
// // // // // //

// A expliquer
LRESULT CALLBACK Wndproc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam){
    switch (uMsg){                  // En fonction des messages Windows
        case WM_DESTROY:            // Si on demande la fermeture de la fenêtre
            PostQuitMessage(0);
            return 0;
        case WM_PAINT:              // Si on demande à dessiner
            {
                PAINTSTRUCT ps;
                HDC hdc = BeginPaint(hWnd, &ps);
                HDC hdcMem = CreateCompatibleDC(hdc);

                RECT rc;
                GetClientRect(hWnd, &rc);
                HBITMAP hBitmap = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
                
                SelectObject(hdcMem, hBitmap);

                FillRect(hdcMem, &ps.rcPaint, (HBRUSH) (COLOR_WINDOW+1));

                // Dessin de la nourriture
                HGDIOBJ oldObject = SelectObject(hdcMem, brush);
                for(int i = 0; i < foodPositions.size(); i++){
                    Ellipse(hdcMem, (int) foodPositions[i].x, (int) foodPositions[i].y, (int) foodPositions[i].x + 10, (int) foodPositions[i].y + 10);
                }
                SelectObject(hdcMem, oldObject);

                for(int i = 0; i < positions.size(); i++){
                    Rectangle(hdcMem, (int) positions[i].x, (int) positions[i].y, (int) positions[i].x + (int) sizes[i].length, (int) positions[i].y + (int) sizes[i].height);
                }
                
                if(selected != -1){
                    HGDIOBJ oldPen = SelectObject(hdcMem, pen);
                    Rectangle(hdcMem, (int) positions[selected].x, (int) positions[selected].y, (int) positions[selected].x + (int) sizes[selected].length, (int) positions[selected].y + (int) sizes[selected].height);
                    SelectObject(hdcMem, oldPen);

                    SetBkMode(hdcMem, TRANSPARENT);                    
                    Rectangle(hdcMem, rc.right - 150, rc.bottom - 200, rc.right, rc.bottom);
                    TextOutA(hdcMem, rc.right - 140, rc.bottom - 190, std::to_string(selected).c_str(), std::to_string(selected).size());
                    int extraversion = (int) (personalities[selected].extr * 100);
                    std::string str_extr = std::to_string(extraversion) + " %";
                    TextOutA(hdcMem, rc.right - 140, rc.bottom - 170, str_extr.c_str(), str_extr.size());
                    int sociabilite = (int) (moods[selected].soci * 100);
                    std::string str_soci = std::to_string(sociabilite) + " %";
                    TextOutA(hdcMem, rc.right - 140, rc.bottom - 150, str_soci.c_str(), str_soci.size());

                    int nrj = (int) (needs[selected].energy * 100);
                    std::string str_nrj = std::to_string(nrj) + " %";
                    TextOutA(hdcMem, rc.right - 140, rc.bottom - 130, str_nrj.c_str(), str_nrj.size());
                }

                BitBlt(hdc, 0, 0, rc.right, rc.bottom, hdcMem, 0, 0, SRCCOPY);
                DeleteObject(hBitmap);
                DeleteDC(hdcMem);

                EndPaint(hWnd, &ps);
            }
            return 0;
        case WM_LBUTTONDOWN:
            {
                int x_lclick = GET_X_LPARAM(lParam);
                int y_lclick = GET_Y_LPARAM(lParam);
                selected = FindNPCAt(x_lclick, y_lclick);
                if(selected != -1){
                    // SetWindowTextA(hWnd, (std::to_string(x_lclick) + " , " + std::to_string(y_lclick)).c_str());
                    SetWindowTextA(hWnd, std::to_string(selected).c_str());
                }
            }
            return 0;
        case WM_RBUTTONDOWN:
            {
                if(selected != -1){
                    int x_rclick = GET_X_LPARAM(lParam);
                    int y_rclick = GET_Y_LPARAM(lParam);
                    ManualPathfinding(selected, x_rclick, y_rclick);
                }
            }
            return 0;
        default:
            return DefWindowProc(hWnd, uMsg, wParam, lParam);
    }
}

// Classe principale
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR pCmdLine, int nCmdShow){
    WNDCLASS cl;
    cl.style = 0;
    cl.lpfnWndProc = Wndproc;
    cl.cbClsExtra = 0;
    cl.cbWndExtra = 0;
    cl.hInstance = hInstance;
    cl.hIcon = 0;
    cl.hCursor = LoadCursor(NULL, IDC_ARROW);
    cl.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    cl.lpszMenuName = 0;
    cl.lpszClassName = "Test";
    RegisterClass(&cl);

    hWnd = CreateWindowA("Test", "Boing", WS_OVERLAPPEDWINDOW, 100, 100, 800, 600, NULL, NULL, hInstance, NULL);
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);

    std::normal_distribution<float> stat(0.5f, 0.15f);
    std::uniform_real_distribution<float> dist_x(0.0f, 760.0f);
    std::uniform_real_distribution<float> dist_y(0.0f, 560.0f);
    for(int i = 0; i < 2; i++){                                                     // 5 positions sur x
        for(int j = 0; j < 2; j++){                                                 // 3 positions sur y
            Personality p;
            p.open = std::clamp(stat(rng), 0.0f, 1.0f);
            p.cons = std::clamp(stat(rng), 0.0f, 1.0f);
            p.extr = std::clamp(stat(rng), 0.0f, 1.0f);
            p.agre = std::clamp(stat(rng), 0.0f, 1.0f);
            p.nevr = std::clamp(stat(rng), 0.0f, 1.0f);

            float pos_x = dist_x(rng);
            float pos_y = dist_y(rng);

            Activity act;
            act.talk = false;
            std::vector<Activity> activities;
            activities.push_back(act);

            Needs nds;
            nds.energy = 1.0f;

            AddNPC({pos_x, pos_y}, {random_vx(rng), random_vx(rng)}, {40.0f, 40.0f}, p, {p.extr}, nds);
        }
    }

    for(int i = 0; i < 5; i++){                                                     // 5 positions sur x
        for(int j = 0; j < 4; j++){                                                 // 3 positions sur y
            float pos_x = dist_x(rng);
            float pos_y = dist_y(rng);

            foodPositions.push_back({pos_x, pos_y});
        }
    }

    // Boucle de jeu
    while(true){
        MSG msg;

        if(PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)){
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if(msg.message == WM_QUIT){
                break;
            }
        } else {
            LARGE_INTEGER now;
            QueryPerformanceCounter(&now);
            float delta = (float) (now.QuadPart - counter.QuadPart) / frequency.QuadPart;
            // SetWindowTextA(hWnd, std::to_string(delta).c_str());
            counter = now;
            InvalidateRect(hWnd, NULL, FALSE);
            UpdateNeeds(delta);
            UpdateMovement(delta);
            UpdatePathfinding(delta);
        }
    }

    return 0;
}

// Ajout de PNJ
void AddNPC(Position pos, Velocity vel, Size size, Personality pers, Mood mood, Needs nds){
    positions.push_back(pos);
    velocities.push_back(vel);
    sizes.push_back(size);
    personalities.push_back(pers);
    moods.push_back(mood);
    needs.push_back(nds);
}

// Vérification de collision 
bool CheckCollision(int i, int j){
    bool ret = false;

    // Détection de collision
    if(positions[i].x <= positions[j].x + sizes[j].length && positions[i].y <= positions[j].y + sizes[j].height &&
    positions[i].x + sizes[i].length > positions[j].x && positions[i].y + sizes[i].height > positions[j].y){

        float overlapX = std::min(positions[i].x + sizes[i].length, positions[j].x + sizes[j].length) - 
                        std::max(positions[i].x, positions[j].x);
        float overlapY = std::min(positions[i].y + sizes[i].height, positions[j].y + sizes[j].height) - 
                        std::max(positions[i].y, positions[j].y);

        // Correction de la collision
        if(overlapX < overlapY){
            float sep = (overlapX + 1.0f) * 0.5f;
            if(positions[i].x < positions[j].x){
                positions[i].x -= sep;
                positions[j].x += sep;
            } else {
                positions[i].x += sep;
                positions[j].x -= sep;
            }
            velocities[i].vx = velocities[i].vx * -1.0f;
            velocities[j].vx = velocities[j].vx * -1.0f;
        } else if(overlapX > overlapY){
            float sep = (overlapY + 1.0f) * 0.5f;
            if(positions[i].y < positions[j].y){
                positions[i].y -= sep;
                positions[j].y += sep;
            } else {
                positions[i].y += sep;
                positions[j].y -= sep;
            }
            velocities[i].vy = velocities[i].vy * -1.0f;
            velocities[j].vy = velocities[j].vy * -1.0f;
        } else {
            float sepX = (overlapX + 1.0f) * 0.5f;
            float sepY = (overlapY + 1.0f) * 0.5f;
            if(positions[i].x < positions[j].x){
                positions[i].x -= sepX;
                positions[j].x += sepX;
            } else {
                positions[i].x += sepX;
                positions[j].x -= sepX;
            }
            if(positions[i].y < positions[j].y){
                positions[i].y -= sepY;
                positions[j].y += sepY;
            } else {
                positions[i].y += sepY;
                positions[j].y -= sepY;
            }
            velocities[i].vx = velocities[i].vx * -1.0f;
            velocities[j].vx = velocities[j].vx * -1.0f;
            velocities[i].vy = velocities[i].vy * -1.0f;
            velocities[j].vy = velocities[j].vy * -1.0f;
        }
        
        ret = true;
    }

    return ret;
}

bool Touches(int i, int j){
    bool ret = false;

    if( positions[i].x <= foodPositions[j].x + 10 && 
        positions[i].y <= foodPositions[j].y + 10 &&
        positions[i].x + sizes[i].length > foodPositions[j].x && 
        positions[i].y + sizes[i].height > foodPositions[j].y){
            ret = true;
    }

    return ret;
}

// Vérifie si l'endroit où on a cliqué correspond à l'emplacement d'un NPC
// Renvoie l'indice du NPC ou -1 si aucun trouvé
int FindNPCAt(int lclick_X, int lclick_Y){
    for(int i = 0; i < positions.size(); i++){
        if(
            lclick_X > positions[i].x && 
            lclick_X < positions[i].x + sizes[i].length &&
            lclick_Y > positions[i].y && 
            lclick_Y < positions[i].y + sizes[i].height
        ){
            return i;
        }
    }

    return -1;
}

void UpdateMovement(float delta){
    RECT rc;
    GetClientRect(hWnd, &rc);

    for(int i = 0; i < positions.size(); i++){
        positions[i].x += velocities[i].vx * delta;
        positions[i].y += velocities[i].vy * delta;

        if(positions[i].x <= 0 || positions[i].x >= rc.right - sizes[i].length){
            if(positions[i].x <= 0){
                positions[i].x = 0;
            } else {
                positions[i].x = rc.right - sizes[i].length;
            }
            velocities[i].vx = velocities[i].vx * -1.0f;
        }
        if(positions[i].y <= 0 || positions[i].y >= rc.bottom - sizes[i].height){
            if(positions[i].y <= 0){
                positions[i].y = 0;
            } else {
                positions[i].y = rc.bottom - sizes[i].height;
            }
            velocities[i].vy = velocities[i].vy * -1.0f;
        }
    }

    for(int i = 0; i < positions.size(); i++){
        for(int j = i + 1; j < positions.size(); j++){
            CheckCollision(i, j);
        }
    }
}


void ManualPathfinding(int selected, float dest_x, float dest_y){
    float dx = dest_x - positions[selected].x;
    float dy = dest_y - positions[selected].y;
    float longueur = sqrt(dx*dx + dy*dy);
    if(longueur > 50.0f){                          
        velocities[selected].vx = (dx / longueur) * 40.0f; // On se rapproche à une vitesse de 40f
        velocities[selected].vy = (dy / longueur) * 40.0f;
    } else {                                        
        velocities[selected].vx = 0.0f;                    // On s'arrête
        velocities[selected].vy = 0.0f;
    }
}

void UpdatePathfinding(float delta){
    for(int i = 0; i < positions.size(); i++){
        int j = FindClosestFood(i);

        float dx, dy;
        if(j != -1 && needs[i].energy < 0.5f){
            dx = foodPositions[j].x - positions[i].x;
            dy = foodPositions[j].y - positions[i].y;
            float longueur = sqrt(dx*dx + dy*dy);
            if(!Touches(i, j)){
                velocities[i].vx = (dx / longueur) * 40.0f; // On se rapproche à une vitesse de 40f
                velocities[i].vy = (dy / longueur) * 40.0f;
            } else {
                needs[i].energy += 0.5f;
                std::clamp(needs[i].energy, 0.0f, 1.0f);
                foodPositions.erase(foodPositions.begin() + j);
            }
        } else {
            Wander(i, delta);
        }
    }

    /*
    if(positions.size() != 1){
        for(int i = 0; i < positions.size(); i++){
            int j = FindClosest(i);
            float dx, dy;
            if(j != -1){
                dx = positions[j].x - positions[i].x;
                dy = positions[j].y - positions[i].y;
            } else {
                dx = velocities[i].vx / 40.0f;
                dy = velocities[i].vy / 40.0f;
            }
            
            float longueur = sqrt(dx*dx + dy*dy);

            /*
            if(moods[i].soci > 0.5f){                           // Si on a encore de la batterie sociale
                if(longueur > 50.0f){                           // Et qu'on n'est pas assez proche du plus proche
                    velocities[i].vx = (dx / longueur) * 40.0f; // On se rapproche à une vitesse de 40f
                    velocities[i].vy = (dy / longueur) * 40.0f;
                    currentTasks[i].activities[0].talk = false;
                } else {                                        // Si on est assez proche
                    velocities[i].vx = 0.0f;                    // On s'arrête
                    velocities[i].vy = 0.0f;
                    currentTasks[i].activities[0].talk = true;
                }
            } else if (moods[i].soci < 0.2f && longueur < 150.0f){ // Si on n'a plus de batterie sociale
                velocities[i].vx = (dx / longueur) * -80.0f;    // ON FUIT
                velocities[i].vy = (dy / longueur) * -80.0f;
                currentTasks[i].activities[0].talk = false;
            } else {
                if(longueur > 50.0f){
                    Wander(i, delta);
                    currentTasks[i].activities[0].talk = false;
                } else {
                    velocities[i].vx = 0.0f;
                    velocities[i].vy = 0.0f;
                    currentTasks[i].activities[0].talk = true;
                }
            }
            SociabilityChange(i, delta);
        }
    }*/

    /*
    if(targets.size() != 0 && positions.size() != 0){
        targets[0] = positions[1];
        float dx = targets[0].x - positions[0].x;
        float dy = targets[0].y - positions[0].y;
        float longueur = sqrt(dx*dx + dy*dy);

        if(longueur > 5.0f){
            velocities[0].vx = (dx / longueur) * 80.0f;
            velocities[0].vy = (dy / longueur) * 80.0f;
        } else {
            velocities[0].vx = 0.0f;
            velocities[0].vy = 0.0f;
        }
    }

    for(int i = 0; i < positions.size(); i++){
        for(int j = i + 1; j < positions.size(); j++){
            CheckCollision(i, j);
        }
    }*/
}

int FindClosest(int i){
    float minDist = 100000.0f;
    int closest = -1;
    if(positions.size() != 1){
        for(int j = 0; j < positions.size(); j++){
            if(j != i){
                float dx = positions[j].x - positions[i].x;
                float dy = positions[j].y - positions[i].y;
                float longueur = sqrt(dx*dx + dy*dy);
                if(longueur < minDist){
                    minDist = longueur;
                    closest = j;
                }
            }
        }
    }
    
    return closest;
}

int FindClosestFood(int i){
    float minDist = 100000.0f;
    int closest = -1;
    if(foodPositions.size() != 0){
        for(int j = 0; j < foodPositions.size(); j++){
            float dx = foodPositions[j].x - positions[i].x;
            float dy = foodPositions[j].y - positions[i].y;
            float longueur = sqrt(dx*dx + dy*dy);
            if(longueur < minDist){
                minDist = longueur;
                closest = j;
            }
        }
    }
    
    return closest;
}

float GetDistance(int i, int j){
    float dx = positions[j].x - positions[i].x;
    float dy = positions[j].y - positions[i].y;
    return sqrt(dx*dx + dy*dy);
}

/*
void SociabilityChange(int i, float delta){
    float extraversion = personalities[i].extr;

    if(currentTasks[i].activities[0].talk){
        moods[i].soci -= 0.1f * personalities[i].extr * delta;
        moods[i].soci = std::clamp(moods[i].soci, 0.0f, personalities[i].extr);
    } else {
        if(moods[i].soci < personalities[i].extr && GetDistance(i, FindClosest(i)) > 100.0f){
            moods[i].soci += 0.1f * personalities[i].extr * delta;
            moods[i].soci = std::clamp(moods[i].soci, 0.0f, personalities[i].extr);
        }
    }
}*/

void UpdateNeeds(float delta){
    for(int i = 0; i < positions.size(); i++){
        needs[i].energy -= 0.05f * delta;
        needs[i].energy = std::clamp(needs[i].energy, 0.0f, 1.0f);
    }
}

void Wander(int i, float delta){
    velocities[i].vx += 1000.0f * delta * random_positive_negative_percent(rng);
    velocities[i].vy += 1000.0f * delta * random_positive_negative_percent(rng);

    float speed = sqrt(velocities[i].vx * velocities[i].vx + velocities[i].vy * velocities[i].vy);

    if(speed > 50.0f) {
        velocities[i].vx = (velocities[i].vx / speed) * 50.0f;
        velocities[i].vy = (velocities[i].vy / speed) * 50.0f;
    } else if(speed < 20.0f){
        velocities[i].vx = (velocities[i].vx / speed) * 20.0f;
        velocities[i].vy = (velocities[i].vy / speed) * 20.0f;
    }
}