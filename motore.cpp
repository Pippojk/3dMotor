#include <iostream>
#include <SDL2/SDL.h>
#include <vector>
#include <math.h>
#include <fstream>
#include <sstream>

int winW = 800;
int winH = 800;

struct point{
    float x, y, z;
};

struct triangle{
    point tri[3];
};

struct mesh{
    std::vector<triangle> trs;


    bool loadFromObjectFile(std::string sFilename){
        std::ifstream f(sFilename);
        if(!f.is_open()) return false;

        std::vector<point> verts;

        while(!f.eof()){
            std::string linea;
            std::getline(f, linea);
if(linea.empty() || linea[0] == '#') continue; // salto commenti e righe vuote

        std::stringstream s(linea);
        std::string prefix;
        s >> prefix;

        if(prefix == "v"){ // vertice
            point v;
            s >> v.x >> v.y >> v.z;
            verts.push_back(v);
        }
        else if(prefix == "f"){ // faccia
            std::vector<int> fInds;
            std::string vertStr;

            while(s >> vertStr){
                std::stringstream ss(vertStr);
                std::string indexStr;

                std::getline(ss, indexStr, '/'); // prendo solo il primo numero (vertice)
                if(!indexStr.empty()){
                    try {
                        int vi = std::stoi(indexStr);
                        fInds.push_back(vi - 1); // OBJ è 1-based
                    } catch(const std::exception &e){
                        std::cerr << "Indice vertice non valido: " << vertStr << std::endl;
                    }
                }
            }

            if(fInds.size() >= 3){
                // se è un triangolo o più, triangoliamo (fan)
                for(size_t i = 1; i < fInds.size() - 1; i++){
                    trs.push_back({
                        verts[fInds[0]],
                        verts[fInds[i]],
                        verts[fInds[i+1]]
                    });
                }
            }
        }
    }

    return true;
}
};

struct matr4x4{
    float matr[4][4] = {0};
};

void moltVectorMatr(point &inp, matr4x4 &matr, point &result){
    result.x = inp.x * matr.matr[0][0] + inp.y * matr.matr[1][0] + inp.z * matr.matr[2][0] + matr.matr[3][0];
    result.y = inp.x * matr.matr[0][1] + inp.y * matr.matr[1][1] + inp.z * matr.matr[2][1]  + matr.matr[3][1];
    result.z = inp.x * matr.matr[0][2] + inp.y * matr.matr[1][2] + inp.z * matr.matr[2][2]  + matr.matr[3][2];
    float w = inp.x * matr.matr[0][3] + inp.y * matr.matr[1][3] + inp.z * matr.matr[2][3]  + matr.matr[3][3];

    if(w != 0){
        result.x /= w;
        result.y /= w;
        result.z /= w;
    }
}

void drawScanline(SDL_Renderer* renderer, int y, int x1, int x2){
    if(x1 > x2) std::swap(x1, x2);
    SDL_RenderDrawLine(renderer, x1, y, x2, y);
}


void fillTriangle(SDL_Renderer* renderer, triangle &t){
    // Ordina per Y
    if(t.tri[1].y < t.tri[0].y) std::swap(t.tri[0], t.tri[1]);
    if(t.tri[2].y < t.tri[0].y) std::swap(t.tri[0], t.tri[2]);
    if(t.tri[2].y < t.tri[1].y) std::swap(t.tri[1], t.tri[2]);

    int x0 = (int)t.tri[0].x;
    int y0 = (int)t.tri[0].y;
    int x1 = (int)t.tri[1].x;
    int y1 = (int)t.tri[1].y;
    int x2 = (int)t.tri[2].x;
    int y2 = (int)t.tri[2].y;

    float invslope1 = 0;
    float invslope2 = 0;

    // ---- parte alta ----
    if(y1 - y0 != 0){
        invslope1 = (float)(x1 - x0) / (y1 - y0);
        invslope2 = (float)(x2 - x0) / (y2 - y0);

        float curx1 = x0;
        float curx2 = x0;

        for(int y = y0; y <= y1; y++){
            drawScanline(renderer, y, (int)curx1, (int)curx2);
            curx1 += invslope1;
            curx2 += invslope2;
        }
    }

    // ---- parte bassa ----
    if(y2 - y1 != 0){
        invslope1 = (float)(x2 - x1) / (y2 - y1);
        invslope2 = (float)(x2 - x0) / (y2 - y0);

        float curx1 = x1;
        float curx2 = x0 + invslope2 * (y1 - y0);

        for(int y = y1; y <= y2; y++){
            drawScanline(renderer, y, (int)curx1, (int)curx2);
            curx1 += invslope1;
            curx2 += invslope2;
        }
    }
}

void drawTriangle(SDL_Renderer* renderer, triangle tri){
    SDL_RenderDrawLine(renderer, tri.tri[0].x, tri.tri[0].y, tri.tri[1].x, tri.tri[1].y);
    SDL_RenderDrawLine(renderer, tri.tri[1].x, tri.tri[1].y, tri.tri[2].x, tri.tri[2].y);
    SDL_RenderDrawLine(renderer, tri.tri[2].x, tri.tri[2].y, tri.tri[0].x, tri.tri[0].y);
}

int main(){
    std::cout<<"scegliere il modello 3D:"<<std::endl;

    std::vector<std::string> poss = {"house", "ship", "person", "monkey"};
    for(int i = 0; i<poss.size(); i++){
        std::cout<<i+1<<")"<<" "<<poss[i]<<std::endl;
    }
    std::string scelta;

    std::cout<<"inserire nome: ";
    std::cin>>scelta;


    if(SDL_Init(SDL_INIT_VIDEO) != 0){
        std::cout<<"errore con sdl2";
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
         "motore 3D",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        winW, winH,       // larghezza e altezza
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );

    if(!window){
        std::cout<<"errore nella creazione della finestra";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED
    );

    if(!renderer){
        std::cout<<"errore nella creazione del renderer";
        SDL_Quit();
        return 1;
    }

    mesh cubeMesh;
    cubeMesh.loadFromObjectFile("3dModels/"+scelta+".obj");
    //creaiamo la matrice di proiezione
    matr4x4 projectionMatrix;

    float fNear = 0.1f;
    float fFar = 1000.0f;
    float fieldOfView = 90.0f;
    float aspectRatio = (float)winW / (float)winH;
    float fFovRad = 1.0f / tanf(fieldOfView * 0.5f / 180.0f * 3.14159f);

    projectionMatrix.matr[0][0] = aspectRatio * fFovRad;
    projectionMatrix.matr[1][1] = fFovRad;
    projectionMatrix.matr[2][2] = fFar / (fFar - fNear);
    projectionMatrix.matr[3][2] = (-fFar * fNear) / (fFar - fNear);
	projectionMatrix.matr[2][3] = 1.0f;
	projectionMatrix.matr[3][3] = 0.0f;


    matr4x4 matRotZ, matRotX, matRotY;

    float fTheta = 0.0f;
    float speed = 0.001f;

    float Zspeed = 0.001f;
    float Zacceleration = 0.1f;

    float Xspeed = 0.001f;
    float Yspeed = 0.001f;

    point posCamera = {0, 0, 0};

    point posLuce = {0, 0, -1};
    float lightL = sqrtf(posLuce.x*posLuce.x + posLuce.y*posLuce.y + posLuce.z*posLuce.z);
    posLuce.x /= lightL; posLuce.y /= lightL; posLuce.z /= lightL;

    bool running = true;
    SDL_Event event;
    while(running){
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false; // esci se chiudi la finestra
            }
            if (event.type == SDL_WINDOWEVENT) {
                if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                    int newW = event.window.data1;
                    int newH = event.window.data2;
                    // Aggiorna il renderer / viewport
                    SDL_RenderSetLogicalSize(renderer, newW, newH);
                }
            }
            if(event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_w){
                Zspeed -= Zacceleration;
            }else if(event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_s){
                Zspeed += Zacceleration;
                
            }else if(event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_a){
                Xspeed += Zacceleration;
                
            }else if(event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_d){
                Xspeed -= Zacceleration;
               
            }else if(event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_q){
                Yspeed += Zacceleration;
                
            }else if(event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_e){
                Yspeed -= Zacceleration;
                
            }


        }

        SDL_SetRenderDrawColor(renderer, 135, 206, 235, 255);
        SDL_RenderClear(renderer);

        fTheta += speed;

        // Rotation Z
	    matRotZ.matr[0][0] = cosf(fTheta);
	    matRotZ.matr[0][1] = sinf(fTheta);
	    matRotZ.matr[1][0] = -sinf(fTheta);
	    matRotZ.matr[1][1] = cosf(fTheta);
	    matRotZ.matr[2][2] = 1;
	    matRotZ.matr[3][3] = 1;

	    // Rotation X
	    matRotX.matr[0][0] = 1;
	    matRotX.matr[1][1] = cosf(fTheta * 0.5f);
	    matRotX.matr[1][2] = sinf(fTheta * 0.5f);
	    matRotX.matr[2][1] = -sinf(fTheta * 0.5f);
	    matRotX.matr[2][2] = cosf(fTheta * 0.5f);
	    matRotX.matr[3][3] = 1;

        //rotation Y
        matRotY.matr[0][0] = cosf(fTheta);
        matRotY.matr[0][2] = sinf(fTheta);
        matRotY.matr[1][1] = 1;
        matRotY.matr[2][0] = -sinf(fTheta);
        matRotY.matr[2][2] = cosf(fTheta);

        for(auto tri : cubeMesh.trs){
            triangle triProjected, triTranslated, triRotatedZ, triRoatedXZ, triRotatedY;

            moltVectorMatr(tri.tri[0], matRotZ, triRotatedZ.tri[0]);
            moltVectorMatr(tri.tri[1], matRotZ, triRotatedZ.tri[1]);
            moltVectorMatr(tri.tri[2], matRotZ, triRotatedZ.tri[2]);

            moltVectorMatr(triRotatedZ.tri[0], matRotX, triRoatedXZ.tri[0]);
            moltVectorMatr(triRotatedZ.tri[1], matRotX, triRoatedXZ.tri[1]);
            moltVectorMatr(triRotatedZ.tri[2], matRotX, triRoatedXZ.tri[2]);

            /*moltVectorMatr(tri.tri[0], matRotY, triRotatedY.tri[0]);
            moltVectorMatr(tri.tri[1], matRotY, triRotatedY.tri[1]);
            moltVectorMatr(tri.tri[2], matRotY, triRotatedY.tri[2]);*/

            triTranslated = triRoatedXZ;

            triTranslated.tri[0].z += 8.0f + Zspeed;
            triTranslated.tri[1].z += 8.0f + Zspeed;
            triTranslated.tri[2].z += 8.0f + Zspeed;

            triTranslated.tri[0].x += Xspeed;
            triTranslated.tri[1].x += Xspeed;
            triTranslated.tri[2].x += Xspeed;

            triTranslated.tri[0].y += Yspeed;
            triTranslated.tri[1].y += Yspeed;
            triTranslated.tri[2].y += Yspeed;

            point line1, line2, normal;

            line1.x = triTranslated.tri[1].x - triTranslated.tri[0].x;
            line1.y = triTranslated.tri[1].y - triTranslated.tri[0].y;
            line1.z = triTranslated.tri[1].z - triTranslated.tri[0].z;

            line2.x = triTranslated.tri[2].x - triTranslated.tri[0].x;
            line2.y = triTranslated.tri[2].y - triTranslated.tri[0].y;
            line2.z = triTranslated.tri[2].z - triTranslated.tri[0].z;

            normal.x = line1.y * line2.z - line1.z * line2.y;
            normal.y = line1.z * line2.x - line1.x * line2.z;
            normal.z = line1.x * line2.y - line1.y * line2.x;

            float l = sqrtf(normal.x*normal.x + normal.y*normal.y + normal.z*normal.z);
			normal.x /= l; normal.y /= l; normal.z /= l;

            float dot = normal.x * (triTranslated.tri[0].x - posCamera.x) +
                        normal.y * (triTranslated.tri[0].y - posCamera.y) +
                        normal.z * (triTranslated.tri[0].z - posCamera.z);

            if(dot < 0){
                float dp = normal.x * posLuce.x +
                           normal.y * posLuce.y +
                           normal.z * posLuce.z;

                dp = std::max(0.1f, dp);

                Uint8 r = (Uint8)(dp * 80);
                Uint8 g = (Uint8)(dp * 120);
                Uint8 b = (Uint8)(dp * 40);

                moltVectorMatr(triTranslated.tri[0], projectionMatrix, triProjected.tri[0]);
                moltVectorMatr(triTranslated.tri[1], projectionMatrix, triProjected.tri[1]);
                moltVectorMatr(triTranslated.tri[2], projectionMatrix, triProjected.tri[2]);

                triProjected.tri[0].x = (triProjected.tri[0].x + 1) * 0.5f * winW; 
                triProjected.tri[0].y = (triProjected.tri[0].y + 1) * 0.5f * winH; 

                triProjected.tri[1].x = (triProjected.tri[1].x + 1) * 0.5f * winW; 
                triProjected.tri[1].y = (triProjected.tri[1].y + 1) * 0.5f * winH; 

                triProjected.tri[2].x = (triProjected.tri[2].x + 1) * 0.5f * winW; 
                triProjected.tri[2].y = (triProjected.tri[2].y + 1) * 0.5f * winH; 

                SDL_SetRenderDrawColor(renderer, r, g, b, 255);
                fillTriangle(renderer, triProjected);
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                drawTriangle(renderer, triProjected);
            }
        }

        SDL_RenderPresent(renderer);
    }

}