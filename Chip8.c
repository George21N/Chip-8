#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>
#include <time.h>

struct chip_8 {
    //the systems components 

    //memory
    //memory is 4 kb 
    unsigned char memory[4096];

    //registers 
    //it has 16 registers -> V0,...,VF
    unsigned char V[16];
    unsigned short I;    //index register
    unsigned short pc;  //program counter


    //display buffer
    unsigned char dbuffer[64*32];   //2048 bytes 

    //The stack (and its pointer)
    unsigned short stack[16];
    unsigned short sp ;

    //timers 
    unsigned char delay_timer ;
    unsigned char sound_timer ;

    //input 
    //0->F
    uint8_t keys[16];


    //draw flag
    unsigned char draw ;    //determines if the screen should be updated 

    unsigned char running ;
    unsigned char opcode ;
};

typedef struct chip_8 Chip8;


//the chips font 
unsigned char font[80] = {
0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
0x20, 0x60, 0x20, 0x20, 0x70, // 1
0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
0x90, 0x90, 0xF0, 0x10, 0x10, // 4
0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
0xF0, 0x10, 0x20, 0x40, 0x40, // 7
0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
0xF0, 0x90, 0xF0, 0x90, 0x90, // A
0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
0xF0, 0x80, 0x80, 0x80, 0xF0, // C
0xE0, 0x90, 0x90, 0x90, 0xE0, // D
0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};


uint8_t keymap[16] = {
    SDLK_1 , SDLK_2 , SDLK_3 , SDLK_4 ,
    SDLK_q , SDLK_w , SDLK_e , SDLK_r ,
    SDLK_a , SDLK_s , SDLK_d , SDLK_f ,
    SDLK_z , SDLK_x , SDLK_c , SDLK_v 
};

//functions
Chip8* chip8init(void);
void loadProgram(Chip8* chip8 , char *program);
void executeOpcode(Chip8* chip8 , uint16_t opcode);
void drawGraphics(Chip8* chip8 , unsigned char Vx , unsigned char Vy , unsigned char N);
void updateScreen(SDL_Renderer *renderer, SDL_Texture *texture, uint32_t *sdl_buffer);
void updateKeys(Chip8* chip8 , SDL_Event event);
int keyIsPressed(Chip8* chip8);


int main(int argc , char **argv){
    if(argc <2){
        printf("Wrong Rom input\n");
        return 1 ;
    }

    Chip8 *chip8 = chip8init();
    

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL initialization failed:\n");
        return 1;
    }

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *window = SDL_CreateWindow("CHIP-8 Emulator", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 320, SDL_WINDOW_SHOWN);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    SDL_Texture *texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,64, 32);


    loadProgram(chip8,argv[1]);

    SDL_Event event;

    Uint32 last_timer_tick = SDL_GetTicks(); 
    while (chip8->running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                chip8->running = 0;
            }
            // TODO: Handle key down / key up events here for CHIP-8 keypad
            updateKeys(chip8 , event);
        }

        uint16_t opcode = (chip8->memory[chip8->pc] << 8) | chip8->memory[chip8->pc + 1];

        executeOpcode(chip8, opcode);
       
        Uint32 now = SDL_GetTicks();
        if(now - last_timer_tick >= 16){
            if(chip8->delay_timer > 0){
                chip8->delay_timer--;
            }
            if(chip8->sound_timer > 0){
                chip8->sound_timer--;
            }
            last_timer_tick += 16 ;
        }

        if (chip8->draw) {
            uint32_t sdl_buffer[64 * 32];
            for (int i = 0; i < 64 * 32; i++) {
                sdl_buffer[i] = chip8->dbuffer[i] ? 0xFFFFFFFF : 0xFF000000; // White or Black
            }

            SDL_UpdateTexture(texture, NULL, sdl_buffer, 64 * sizeof(uint32_t));
            SDL_RenderClear(renderer);
            SDL_RenderCopy(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);

            chip8->draw = 0; // Reset draw flag
        }

        SDL_Delay(2); 
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    free(chip8);

    printf("Emulator shut down successfully.\n");
    return 0;
}


Chip8* chip8init(void){
    Chip8* chip8 = malloc(sizeof(Chip8));
    if(chip8 == NULL){
        printf("Error !!! could not allocate memory\n");
        exit(1);
    } 

    memset(chip8,0,sizeof(Chip8));

    for(int i = 0 ; i< 80 ; i++){
        chip8->memory[0x50 + i] = font[i];
    }

    chip8->running = 1 ;
    chip8->pc = 0x200 ;
    chip8->opcode = 0 ;
    chip8->I = 0 ;
    chip8->sp =0 ;
    chip8->draw = 0 ;

    srand(time(NULL));

    return chip8 ;

}

void loadProgram(Chip8* chip8 , char *program){
    FILE *f = fopen(program,"rb");
    if(f==NULL){
        printf("Error !!! could not load the program\n");
        exit(1);
    }

    fseek(f,0,SEEK_END);
    long fSize = ftell(f);
    rewind(f);

    char *buffer = (char*)malloc(sizeof(char) * fSize);

    if(buffer == NULL){
        printf("Error !!! not enough memory to load the program\n");
        exit(1);
    }


    size_t result = fread(buffer,1,fSize,f);
    if(result != fSize){
        printf("Error !!! could not read program bytes \n");
        exit(1);
    }  

    memcpy(&chip8->memory[chip8->pc], buffer, fSize);

    fclose(f);
    free(buffer);
}

void updateKeys(Chip8* chip8, SDL_Event event){
    if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
        uint8_t state = (event.type == SDL_KEYDOWN) ? 1 : 0;
        for (int i = 0; i < 16; i++) {
            if (event.key.keysym.sym == keymap[i]) {
                chip8->keys[i] = state;
                break;
            }
        }
    }
}


void executeOpcode(Chip8* chip8 , uint16_t opcode){

    unsigned char X = (opcode & 0x0F00) >> 8 ;
    unsigned char Y = (opcode & 0x00F0) >> 4 ;
    unsigned char N = (opcode & 0x000F);
    unsigned char NN = (opcode & 0x00FF);
    uint16_t NNN = (opcode & 0x0FFF);

    chip8->pc +=2;


    switch ((opcode & 0xF000) >> 12){
    case 0x0:
        if((opcode & 0x000F) == 0x0000){
            //00E0 
            memset(chip8->dbuffer,0,64*32);
        }
        else if((opcode & 0x00FF) == 0x00EE){
            //00EE
            chip8->pc = chip8->stack[--chip8->sp];
        }
        break;
    case 0x1:
        //1NNN
        chip8->pc = NNN ;
        break;
    case 0x2:
        //2NNN
        chip8->stack[chip8->sp++] = chip8->pc ; 
        chip8->pc = NNN ;
        break;
    case 0x3:
        //3XNN
        if(chip8->V[X] == NN){
            chip8->pc += 2 ;
        }
        break;
    case 0x4:
        //4XNN
        if(chip8->V[X] != NN){
            //skip the next instruction 
            chip8->pc += 2 ;
        }
        break;
    case 0x5:
        //5XY0
        if(chip8->V[X] == chip8->V[Y]){
            chip8->pc += 2 ;
        }
        break;
    case 0x6:
        //6XNN
        chip8->V[X] = NN ;
        break;
    case 0x7:
        //7XNN
        chip8->V[X] += NN ;
        break;
    case 0x8:
        if((opcode & 0x000F) == 0x0000){
            //8XY0
            chip8->V[X] = chip8->V[Y] ;
        }
        else if((opcode & 0x000F) == 0x0001){
            //8XY1
            chip8->V[X] = chip8->V[X] | chip8->V[Y] ;
        }
        else if((opcode & 0x000F) == 0x0002){
            //8XY2
            chip8->V[X] = chip8->V[X] & chip8->V[Y] ;
        }
        else if((opcode & 0x000F) == 0x0003){
            //8XY3
            chip8->V[X] = chip8->V[X] ^ chip8->V[Y] ;
        }        
        else if((opcode & 0x000F) == 0x0004){
            //8XY4
           chip8->V[X] += chip8->V[Y];

           if(chip8->V[Y] > chip8->V[X]){
            chip8->V[0xF] = 1 ;
           }
           else{
            chip8->V[0xF] = 0 ;
           }

        }
        else if((opcode & 0x000F) == 0x0005){
            //8XY5
            if(chip8->V[Y] > chip8->V[X]){
                chip8->V[0xF] = 0 ;
            }
            else{
                chip8->V[0xF] = 1 ;
            }

            chip8->V[X] -= chip8->V[Y];
        }
        else if((opcode & 0x000F) == 0x0006){
            //8XY6
            chip8->V[0xF] = chip8->V[X] & 0x1 ;
            chip8->V[X] >>= 1 ;

        }
        else if((opcode & 0x000F) == 0x0007){
          //8XY7
          if(chip8->V[Y] >= chip8->V[X]){
            chip8->V[0xF] = 1 ;
          }
          else{
            chip8->V[0xF] = 0 ;
          }
          chip8->V[X] = chip8->V[Y] - chip8->V[X];
        }
        else if((opcode & 0x000F) == 0x000E){
            //8XYE
            chip8->V[0xF] = chip8->V[X] >> 7 ;
            chip8->V[X] <<= 1 ;
        }
        break;
    case 0x9:
        //9XY0
        if(chip8->V[X] != chip8->V[Y]){
            chip8->pc += 2 ;
        }
        break;
    case 0xA:
        //ANNN
        chip8->I = NNN ;
        break;
    case 0xB:
        //BNNN
        chip8->pc = chip8->V[0] + NNN ; 
        break;
    case 0xC:
        //CXNN
        chip8->V[X] = rand() & NN ; 
        break;
    case 0xD:
        //DXYN
        drawGraphics(chip8,chip8->V[X],chip8->V[Y],N);
        break;
    case 0xE:
        if((opcode & 0x00FF) == 0x009E){
            //EX9E
           if(chip8->keys[chip8->V[X]] == 1){
                chip8->pc += 2 ;
           }
        }
        else if((opcode & 0x00FF) == 0x00A1){
            //EXA1
            if(chip8->keys[chip8->V[X]] == 0){
                chip8->pc += 2 ;
            }
        }
        break;
    case 0xF:
        if((opcode & 0x000F) == 0x0007){
            //FX07
            chip8->V[X] = chip8->delay_timer ;
        }
        else if ((opcode & 0x000F) == 0x000A){
            //FX0A
            int key = keyIsPressed(chip8);
            if(key != -1){
                chip8->V[X] = key;
            }
            else{
                chip8->pc -= 2 ;//so that it keeps repeating the same opcode until a key press
            }
        }
        else if ((opcode & 0x000F) == 0x0005){
            if((opcode & 0x00F0)== 0x0010){
                //FX15
                chip8->delay_timer = chip8->V[X] ;
            }
            else if((opcode & 0x00F0)== 0x0050){
                //fx55
                unsigned short mem = chip8->I ;
                for(int reg = 0 ; reg <= X ; reg++){
                    chip8->memory[mem] = chip8->V[reg];
                    mem++;
                }
            }   
            else if((opcode & 0x00F0)== 0x0060){
                //fx65
                unsigned short mem = chip8->I ;
                for(int reg = 0 ; reg <= X ; reg++){
                    chip8->V[reg] = chip8->memory[mem];
                    mem++;
                }                
            } 
        }
        else if ((opcode & 0x000F) == 0x0008){
            //FX18
            chip8->sound_timer = chip8->V[X] ;
        }
        else if ((opcode & 0x000F) == 0x000E){
            //FX1E
            chip8->I += chip8->V[X] ;
        }
        else if ((opcode & 0x000F) == 0x0009){
            //FX29
            chip8->I = 0x50 + (chip8->V[X]*5);//the starting location for the font is 0x50
        }
        else if ((opcode & 0x000F) == 0x0003){
            //FX33
            chip8->memory[chip8->I] = chip8->V[X] /100 ;
            chip8->memory[chip8->I+1] = (chip8->V[X]/10)%10 ;
            chip8->memory[chip8->I+2] = chip8->V[X] % 10 ;
        }
        break;
    default:
        printf("Not a supported op code \n");
        break;
    }

}

void drawGraphics(Chip8* chip8 ,unsigned char Vx , unsigned char Vy , unsigned char N) {
    chip8->V[0xF] = 0 ;

    for(int yline = 0 ; yline < (int) N ; yline++){
        unsigned short pixel = chip8->memory[chip8->I + yline];

        for(int xline = 0 ; xline < 8 ; xline ++){
            
            if((pixel & (0x80 >> xline)) != 0){
                

                int x = (Vx + xline) % 64 ;
                int y = (Vy + yline) % 32 ;

                if(chip8->dbuffer[x + (y*64)] == 1){
                    chip8->V[0xF] = 1 ;
                }

                chip8->dbuffer[x + (y*64)] ^= 1 ;
            }
        }


    }

    chip8->draw = 1 ;
}

void updateScreen(SDL_Renderer *renderer, SDL_Texture *texture, uint32_t *sdl_buffer){
    // 1. Copy your CHIP-8 64x32 pixel array into the SDL texture
    SDL_UpdateTexture(texture, NULL, sdl_buffer, 64 * sizeof(uint32_t));

    // 2. Clear the screen, draw the texture, and present it
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}


int keyIsPressed(Chip8* chip8){
    for(int i = 0 ; i < 16 ; i++){
        if(chip8->keys[i] == 1){
            return i ;
        }
    }
    return -1 ;
}
