/*
 * tetris.c
 *
 * Created: 11/26/2026 11:54:16 AM
 * Author: MANHH
 */

#include <io.h>
#include <glcd.h>
#include <delay.h>
#include <font5x7.h>


#define COLS        12
#define ROWS        16
#define PIXEL       3   //do rong 1 pixel trong game
#define BLOCK_DELAY 300 //ms
#define pixel_check(b, r, c)    ((b >> (15 - (4*r + c))) & 0x01)


typedef struct {
    unsigned char x, y;         //vi tri cua block tren board
    unsigned char shape, angle; //hinh dang, goc xoay    
} Block;

// o i s z l j t (16b)
static unsigned short shapes[7][4] = {
    // 0, 90, 180, 270
    {0xcc00, 0xcc00, 0xcc00, 0xcc00},
    {0xf000, 0x8888, 0xf000, 0x8888},
    {0x6c00, 0x8c40, 0x6c00, 0x8c40},
    {0xc600, 0x4c80, 0xc600, 0x4c80},
    {0x88c0, 0x2e00, 0xc440, 0xe800},
    {0x44c0, 0xe200, 0xc880, 0x8e00},
    {0xe400, 0x8c80, 0x4e00, 0x4c40}
};

static unsigned int board[ROWS][COLS];

static const unsigned short line_streak_points[5] = {0, 100, 300, 500, 800};

static Block cur_block;
static unsigned char next_shape, game_state;
static unsigned short lines;
static unsigned int scores;
static unsigned char game_over;
static unsigned char level;


static unsigned char check(unsigned char shape, unsigned char angle, unsigned char nx, unsigned char ny) {
    unsigned short block = shapes[shape][angle];
    
    for (unsigned char r = 0; r < 4; r++) {
        for (unsigned char c = 0; c < 4; c++) {
            if (!pixel_check(block, r, c)) continue;
            
            unsigned char x = nx + c;
            unsigned char y = ny + r;
            if (x < 0 || x >= COLS || y >= ROWS) return 1; // ngoai board
            if (y >= 0 && board[y][x]) return 1; // de len nhau    
        } 
    }    
}


// 1 return error, 0 normal
static void block_spawn() {
    cur_block.shape = next_shape;
    next_shape = rand() % 7;
    cur_block.angle = 0;  
    cur_block.x = 0;
    cur_block.y = 0;
    
    if (check(cur_block.shape, cur_block.angle, cur_block.x, cur_block.y))
        game_over++;
}


static void move(unsigned char direction) {
    if (!check(cur_block.shape, cur_block.angle, cur_block.x + direction, cur_block.y))
        cur_block.x += direction;
}


static void rotate() {
    if (!check(cur_block.shape, (cur_block.angle + 1) % 4 , cur_block.x, cur_block.y))
        cur_block.angle = (cur_block.angle + 1) % 4;
}

static unsigned char grounded() {
    return check(cur_block.shape, cur_block.angle, cur_block.x, cur_block.y + 1);
}

static void lock_block() {
    unsigned short block = shapes[cur_block.shape][cur_block.angle];

    for (unsigned char r = 0; r < 4; r++) {
        for (unsigned char c = 0; c < 4; c++) {
            if (pixel_check(block, r, c) && cur_block.y + r >= 0)
                board[cur_block.y + r][cur_block.x + c] = 1;
        }
    }
}

static unsigned char check_line() {
    unsigned char lines = 0;
    char y = ROWS - 1;

    while (y >= 0) {
        unsigned char full = 1;
        for (unsigned char x = 0; x < COLS; x++) {
            if (!board[y][x]) {
                full = 0;
                break;
            }
        }

        if (full) {
            for (unsigned char yn = y; yn > 0; yn--) {
                //memcpy(dest, src, size)
                memcpy(board[yn], board[yn-1], COLS);
            }
            // dest, value, size
            memset(board[0], 0, COLS);
            lines++; //1 hang day du
        }else y--;
    }

    return lines;
}


static void 







void init() {
    DDRB = 0x00;
    PORTB = 0x0d;
    GLCDINIT_t glcd_init_data;
    DDRD = 0x80;
    PORTD = 0x80;
    glcd_init_data.font = font5x7;
    glcd_init_data.temp_coef = 80;
    glcd_init_data.bias = 3;   
    glcd_init_data.vlcd = 65;
    glcd_init(&glcd_init_data);
}


void main(void)
{
while (1)
    {
    // Please write your application code here

    }
}
