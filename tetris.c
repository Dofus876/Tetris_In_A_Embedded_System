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
#include <stdlib.h>


#define COLS        12
#define ROWS        16
#define PIXEL       3   //do rong 1 pixel trong game
#define NEXT_PIXEL  2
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

static unsigned char board[ROWS][COLS];

static const unsigned short line_streak_points[5] = {0, 100, 300, 500, 800};

// char 1b
// short/int 2b
// long 4b
static Block cur_block;
static unsigned char next_shape;
static unsigned short lines;
static unsigned long scores;
static unsigned char game_over;
static unsigned char level;
static unsigned char last_btn = 0;
static unsigned char last_mid = 0;

// dat thu vi tri nx ny
// 1 la va cham, 0 la binh thuong
static unsigned char check(unsigned char shape, unsigned char angle, signed char nx, signed char ny) {
    unsigned short block;
    unsigned char r, c;
    signed char x, y;

    block = shapes[shape][angle];

    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            if (!pixel_check(block, r, c)) continue;
            
            x = nx + c;
            y = ny + r;
            if (x < 0 || x >= COLS || y >= ROWS) return 1; // ngoai board
            if (y >= 0 && board[y][x]) return 1; // de len nhau    
        } 
    }
    
    return 0;
}


// sinh khoi moi
static void block_spawn() {
    cur_block.shape = next_shape;
    next_shape = (char)(rand() % 7);
    cur_block.angle = 0;  
    cur_block.x = 4;    //cho block moi ra giua @@
    cur_block.y = 0;
    
    if (check(cur_block.shape, cur_block.angle, cur_block.x, cur_block.y))
        game_over = 1;
}


// di chuyen 
static void move(signed char direction) {
    if (!check(cur_block.shape, cur_block.angle, cur_block.x + direction, cur_block.y))
        cur_block.x += direction;
}


// quay khoi
static void rotate() {
    if (!check(cur_block.shape, (cur_block.angle + 1) % 4 , cur_block.x, cur_block.y))
        cur_block.angle = (cur_block.angle + 1) % 4;
}


static unsigned char grounded() {
    return check(cur_block.shape, cur_block.angle, cur_block.x, cur_block.y + 1);
}

// viet khoi len board
static void lock_block() {
    unsigned short block;
    unsigned char r, c;

    block = shapes[cur_block.shape][cur_block.angle];

    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            if (pixel_check(block, r, c) && cur_block.y + r >= 0 && cur_block.x + c >= 0)
                board[cur_block.y + r][cur_block.x + c] = 1;
        }
    }
}


// kiem tra hang full
static unsigned char check_line() {
    unsigned char cleared = 0;
    signed char y = ROWS - 1;
    unsigned char full, x, yn;

    while (y >= 0) {
        full = 1;

        for (x = 0; x < COLS; x++) {
            if (!board[y][x]) {
                full = 0;
                break;
            }
        }

        if (full) {
            for (yn = y; yn > 0; yn--) {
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
    unsigned char lines_streak;

    lock_block(); // ghi vao board
    lines_streak = check_line();
    scores += (unsigned long) 1 * line_streak_points[lines_streak] * (level + 1); // diem tinh bang so hang an * level
    lines += lines_streak; // cong them so hang an diem
    level = lines / 15; //15 hang = 1 level
    if (level > 9) level = 9;
    block_spawn();
}

// roi nhanh
static void fast_drop() {
    unsigned char y_start, dropped;

    y_start = cur_block.y;
    while (!grounded())
        cur_block.y++;
    
    dropped = cur_block.y - y_start;
    scores += (unsigned long) dropped; // cong 1 diem moi hang fast drop

    // fast drop xong thi chac chan block da cham day
    redeem();
}

// toc do roi
static unsigned short gravity_ms() {
    return 600 - (unsigned short)level * 50; // moi level thoi gian roi giam 50ms
}


/* Ve vao man hinh */
static void print_u8(unsigned char v) {
    // 0-255
    char buf[3]; char i = 0;
    if (v == 0) { glcd_putchar('0'); return; }
    while (v > 0) { buf[i++] = '0' + (v % 10); v /= 10; }
    while (i > 0) glcd_putchar(buf[--i]);
}

static void print_u16(unsigned short v) {
    // 0-65535
    char buf[5]; char i = 0;
    if (v == 0) { glcd_putchar('0'); return; }
    while (v > 0) { buf[i++] = '0' + (v % 10); v /= 10; }
    while (i > 0) glcd_putchar(buf[--i]);
}

static void print_u32(unsigned long v) {
    // 0- 4 294 967 295
    char buf[10]; char i = 0;
    if (v == 0) { glcd_putchar('0'); return; }
    while (v > 0) { buf[i++] = '0' + (v % 10); v /= 10; }
    while (i > 0) glcd_putchar(buf[--i]);
}

static void clear_area(GLCDX_t left, GLCDY_t top, GLCDX_t width, GLCDY_t height) {
    GLCDX_t i, j;
    for (i = left; i < left + width; i++) {
        for (j = top; j < top + height; j++) {
            glcd_putpixel(i, j, 0); // 0 la mau nen (xoa)
        }
    }
}

static void draw_game() {
    unsigned char y, x, r, c, px, py;
    unsigned short block, n;

    // lam moi man hinh (man hinh dang bi nhay cham)
    // xoa board
    clear_area(0, 0, 37, 48);

    glcd_line(37, 0, 37, 47);
    
    
    for (y = 0; y < ROWS; y++){
        for (x = 0; x < COLS; x++) {
            if (board[y][x]) {
                // Draws a filled-in rectangular bar, using relative coordinates.
                // The bar is filled using the current fill pattern and fill color.
                // No outline is drawn.
                //void glcd_barrel(GLCDX_t left, GLCDY_t top, GLCDX_t width, GLCDY_t height);
                glcd_barrel(x*PIXEL, y*PIXEL, PIXEL, PIXEL);
            }
        }
    }

    block = shapes[cur_block.shape][cur_block.angle];

    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            if (pixel_check(block, r, c) && cur_block.y + r >= 0) {
                px = (cur_block.x + c) * PIXEL;
                py = (cur_block.y + r) * PIXEL;
                glcd_barrel(px, py, PIXEL, PIXEL);
            }
        }
    }


    
    glcd_outtextxy(40, 0, "Score:");
    glcd_moveto(40, 8); 
    print_u32(scores % 100000);

    glcd_outtextxy(40, 16, "Ln:");
    glcd_moveto(52, 16); print_u16(lines % 1000);

    glcd_outtextxy(40, 24, "Lv:");
    glcd_moveto(52, 24); print_u8(level);


    glcd_outtextxy(40, 32, "Next:");
    
    // Xóa khu vực hiển thị khối Next trước khi vẽ khối mới
    // Tọa độ: x từ 40 đến 84 (40+44), y từ 40 đến 48 (40+8)
    clear_area(40, 40, 44, 8);
    
    n = shapes[next_shape][0];
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            if (pixel_check(n, r, c))
                glcd_barrel(44 + c*NEXT_PIXEL, 42 + r*NEXT_PIXEL, NEXT_PIXEL, NEXT_PIXEL);
        }
    }
}



void init() {
    //bt1 b2
    //bt2 b3
    //bt3 b0
    //nut giua ma tran(row2 e1, col2 c5)
    GLCDINIT_t glcd_init_data;
    DDRB  = 0x00;
    PORTB = 0x0d;

    DDRE.1 = 1; PORTE.1 = 1;
    DDRC.5 = 0; PORTC.5 = 1;

    DDRD  = 0x80;
    PORTD = 0x80;
    glcd_init_data.font = font5x7;
    glcd_init_data.temp_coef = 80;
    glcd_init_data.bias = 3;
    glcd_init_data.vlcd = 65;
    glcd_init(&glcd_init_data);

    memset(board, 0, sizeof(board));
    scores = 0;
    lines = 0;
    level = 0;
    game_over = 0;
    next_shape = (char)(rand() % 7);
}

// xu li nut
static unsigned char scan_mid_button() {
    unsigned char pressed;

    PORTE.1 = 0;              // keo row xuong low 
    delay_us(10);
    pressed = !PINC.5;        // neu col xuong low tuc la nhan r
    PORTE.1 = 1;              // keo lai len high

    return pressed;
}

static void handle_input() {
    unsigned char btn, pressed, mid;

    btn = PINB & 0x0d;      // lay ra 3 chan button
    pressed = ~btn & last_btn;
    last_btn = btn;

    if (pressed & 0x01) move(-1);
    if (pressed & 0x04) move(1);
    if (pressed & 0x08) rotate();


    mid = scan_mid_button();
    if (mid && !last_mid) fast_drop();
    last_mid = mid;
}



// ch tu viet
void main() {
    unsigned short drop_time = 0;
    unsigned char btn, pressed;

    while (1) {                          
        drop_time = 0;
        init();
        block_spawn();

        // ===== VÒNG CHƠI =====
        while (!game_over) {
            draw_game();
            handle_input();

            delay_ms(10);
            drop_time += 10;

            if (drop_time >= gravity_ms()) {
                drop_time = 0;
                if (!grounded()) cur_block.y++;
                else redeem();
            }
        }

        // ===== GAME OVER =====
        glcd_clear();
        glcd_outtextxy(12, 16, "GAME OVER");
        glcd_outtextxy(12, 32, "Score:");
        glcd_moveto(54, 32);
        print_u32(scores);

        // chờ nhả nút (tránh nhấn nhầm ngay lúc thua)
        delay_ms(500);
        last_btn = PINB & 0x0d;

        // chờ bấm nút xoay (PB3) để chơi lại
        while (1) {
            btn     = PINB & 0x0d;
            pressed = ~btn & last_btn;      // active-low: nhấn = 0
            last_btn = btn;

            if (pressed & 0x08) break;      // PB3 vừa nhấn → chơi lại
            delay_ms(10);
        }
    }
}
