/*
 * tetris.c
 *
 * Created: 11/26/2026 11:54:16 AM
 * Author: MANHH
 */

#include <io.h>
#include <glcd.h>
#include <delay.h>
#include <string.h>
#include <font5x7.h>


#define COLS        12
#define ROWS        16
#define PIXEL       3   //do rong 1 pixel trong game
#define BLOCK_DELAY 300 //ms
#define pixel_check(b, r, c)    ((b >> (15 - (4*r + c))) & 0x01)



typedef struct {
    signed char x, y;           //vi tri cua block tren board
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
static unsigned char next_shape;
static unsigned short lines;
static unsigned int scores;
static unsigned char game_over;
static unsigned char level;


static unsigned char check(unsigned char shape, unsigned char angle, signed char nx, signed char ny) {
    unsigned short block = shapes[shape][angle];
    
    for (unsigned char r = 0; r < 4; r++) {
        for (unsigned char c = 0; c < 4; c++) {
            if (!pixel_check(block, r, c)) continue;
            
            signed char x = nx + c;
            signed char y = ny + r;
            if (x < 0 || x >= COLS || y >= ROWS) return 1; // ngoai board
            if (y >= 0 && board[y][x]) return 1; // de len nhau    
        } 
    }
    
    return 0;
}


// 1 return error, 0 normal
static void block_spawn() {
    cur_block.shape = next_shape;
    next_shape = rand() % 7;
    cur_block.angle = 0;  
    cur_block.x = 4;    //cho block moi ra giua @@
    cur_block.y = 0;
    
    if (check(cur_block.shape, cur_block.angle, cur_block.x, cur_block.y))
        game_over++;
}


static void move(signed char direction) {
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
            if (pixel_check(block, r, c) && cur_block.y + r >= 0 && cur_block.x + c >= 0)
                board[cur_block.y + r][cur_block.x + c] = 1;
        }
    }
}

static unsigned char check_line() {
    unsigned char cleared = 0;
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
            cleared++; //1 hang day du
        }else y--;
    }

    return cleared;
}


// sau khi block cham day (dung lai) thi thuc hien redeem
static void redeem() {
    lock_block(); // ghi vao board
    unsigned char lines_streak = check_line();
    scores += (unsigned int) 1 * line_streak_points[lines_streak] * (level + 1); // diem tinh bang so hang an * level
    lines += lines_streak; // cong them so hang an diem
    level = lines / 15; //15 hang = 1 level
    if (level > 9) level = 9;
    block_spawn();
}

static void fast_drop() {
    unsigned char y_start = cur_block.y;
    while (!grounded())
        cur_block.y++;
    
    unsigned char dropped = cur_block.y - y_start;
    score += (unsigned int) dropped; // cong 1 diem moi hang fast drop

    // fast drop xong thi chac chan block da cham day
    redeem();
}

static unsigned short gravity_ms() {
    return 600 - (unsigned short)level * 50; // moi level thoi gian roi giam 50ms
}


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

/* Ve vao man hinh */







void main(void)
{
while (1)
    {
    // Please write your application code here

    }
}
