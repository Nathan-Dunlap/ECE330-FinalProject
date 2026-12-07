/* USER CODE BEGIN Header */
/**
******************************************************************************
* @file : main.c LAB6
* @brief : Main program body
******************************************************************************
* @attention
*
* Copyright (c) 2022 STMicroelectronics.
* All rights reserved.
*
* This software is licensed under terms that can be found in the LICENSE file
* in the root directory of this software component.
* If no LICENSE file comes with this software, it is provided AS-IS.
*
******************************************************************************
*/
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_host.h"
#include "seg7.h"
#include <string.h>
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */
/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE BEGIN PTD */

typedef enum {
    STATE_TITLE,
    STATE_P1_PLACE,
    STATE_P2_PLACE,
    STATE_P1_SHOOT,
    STATE_P2_SHOOT,
    STATE_GAME_OVER
} GameState;

typedef struct {
    uint32_t boat_v;
    uint32_t boat_h;
    uint32_t shot_v;
    uint32_t shot_h;
    uint8_t boats_remaining;
} PlayerData;

typedef struct {
    uint8_t x;
    uint8_t y;
    uint8_t map_sel;
    uint8_t visible;
    uint8_t blink_cnt;
    uint8_t placing_size;
    uint8_t boats_single;
    uint8_t boats_double;
} Cursor;

/* USER CODE END PTD */
/* USER CODE END PTD */
/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define DISP_DIGITS 8
#define PWM_STEPS 16

/* Adjust this based on how frequently BS_DisplayISR is called. */
#define BLINK_HALF 63 /* about 0.5 s at a 1 kHz timer, counting full scans */

/* Song indexes defined in BS_LoadSong() */
#define SFX_SPLASH_START 0
#define SFX_SPLASH_LEN   4

#define SFX_BOOM_START   4
#define SFX_BOOM_LEN     4

#define SFX_WIN_START    8
#define SFX_WIN_LEN      16
/* USER CODE END PD */
/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */
/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;
I2S_HandleTypeDef hi2s3;
SPI_HandleTypeDef hspi1;
TIM_HandleTypeDef htim7;
/* USER CODE BEGIN PV */
int DelayValue = 50;
/* USER CODE END PV */
/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM7_Init(void);
void MX_USB_HOST_Process(void);
void BS_DisplayISR(void);
/* USER CODE BEGIN PFP */
//void Play_Note(int note,int size,int tempo,int space);
extern void Seven_Segment_Digit (unsigned char digit, unsigned char hex_char,
unsigned char dot);
extern void Seven_Segment_Raw(unsigned char digit, unsigned char raw_mask);
//extern void Seven_Segment(unsigned int HexValue);
/* USER CODE END PFP */
/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
char ramp = 0;
char RED_BRT = 0;
char GREEN_BRT = 0;
char BLUE_BRT = 0;
char RED_STEP = 1;
char GREEN_STEP = 2;
char BLUE_STEP = 3;
char DIM_Enable = 0;
char Music_ON = 0;
int TONE = 0;
int COUNT = 0;
int INDEX = 0;
int Note = 0;
int Save_Note = 0;
int Vibrato_Depth = 1;
int Vibrato_Rate = 40;
int Vibrato_Count = 0;
char Animate_On = 0;
char Message_Length = 0;
char *Message_Pointer = 0;
char *Save_Pointer = 0;
int Delay_msec = 0;
int Delay_counter = 0;
Music Song[100];
GameState game_state = STATE_TITLE;
PlayerData player[2];
Cursor cursor;
volatile uint8_t disp_buf[DISP_DIGITS]; // character codes for scrolling messages
uint8_t seg_buf[DISP_DIGITS]; // raw segments combined for each digit
uint8_t seg_full[DISP_DIGITS]; // normal-bright game pieces
uint8_t seg_dim[DISP_DIGITS]; // dim markers, mostly misses
uint8_t brightness[DISP_DIGITS]; // used by the marquee/PWM code
uint8_t pwm_cnt = 0;
uint8_t row_select = 0;
uint16_t row_timer = 0;
uint8_t active_player = 0;
uint8_t cursor_side = 0;
/* Short display messages. These use the custom character values from seg7.h. */
#define MSG_BUF_LEN 48
static char msg_buf[MSG_BUF_LEN];
static const char title_msg[] = {
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,
CHAR_B,CHAR_A,CHAR_T,CHAR_T,CHAR_L,CHAR_E,CHAR_S,CHAR_H,CHAR_I,CHAR_P,
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE
,SPACE
};
static const char p1_msg[] = {
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,
CHAR_P,CHAR_L,CHAR_A,CHAR_Y,CHAR_E,CHAR_R,SPACE,CHAR_1,
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE
};
static const char p2_msg[] = {
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,
CHAR_P,CHAR_L,CHAR_A,CHAR_Y,CHAR_E,CHAR_R,SPACE,CHAR_2,
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE
};
static const char p1win_msg[] = {
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,
CHAR_P,CHAR_1,SPACE,CHAR_W,CHAR_I,CHAR_N,CHAR_S,SPACE,
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE
};
static const char p2win_msg[] = {
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,
CHAR_P,CHAR_2,SPACE,CHAR_W,CHAR_I,CHAR_N,CHAR_S,SPACE,
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE
};
static const char place_msg[] = {
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,
CHAR_P,CHAR_L,CHAR_A,CHAR_C,CHAR_E,SPACE,CHAR_B,CHAR_O,CHAR_A,CHAR_T,CHAR_S,
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE
};
static const char hit_msg[] = {
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,
CHAR_H,CHAR_I,CHAR_T,SPACE,
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE
};
static const char miss_msg[] = {
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,
CHAR_M,CHAR_I,CHAR_S,CHAR_S,
SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE
};
// Loads a message into the scrolling display buffer.
void BS_SetMessage(const char *msg, uint8_t len)
{
memcpy(msg_buf, msg, len);
Message_Pointer = &msg_buf[0];
Save_Pointer = &msg_buf[0];
Message_Length = len;
Delay_msec = 150;
Delay_counter = 0;
Animate_On = 1;
}
static void BS_StopMessage(void)
{
Animate_On = 0;
}
// Read one vertical board bit. The two rows are packed into one 32-bit value.
uint8_t BS_BitV(uint32_t bitmap, uint8_t row, uint8_t col)
{
uint8_t shift = (row == 0) ? (31 - col) : (15 - col);
return (bitmap >> shift) & 1;
}
// Read one horizontal board bit. There are 3 rows with 8 spots each.
uint8_t BS_BitH(uint32_t bitmap, uint8_t row, uint8_t col)
{
uint8_t shift = (row * 8) + col;
return (bitmap >> shift) & 1;
}
void BS_SetBitV(uint32_t *bitmap, uint8_t row, uint8_t col)
{
uint8_t shift = (row == 0) ? (31 - col) : (15 - col);
*bitmap |= (1UL << shift);
}
void BS_SetBitH(uint32_t *bitmap, uint8_t row, uint8_t col)
{
uint8_t shift = (row * 8) + col;
*bitmap |= (1UL << shift);
}
uint8_t BS_CanPlaceV(uint32_t bitmap, uint8_t row, uint8_t col, uint8_t len)
{
if (col > 15) return 0;
if (len == 1) {
if (row > 1) return 0;
return (BS_BitV(bitmap, row, col) == 0);
} else {
if (row != 0) return 0;
return (BS_BitV(bitmap, 0, col) == 0 &&
BS_BitV(bitmap, 1, col) == 0);
}
}
uint8_t BS_CanPlaceH(uint32_t bitmap, uint8_t row, uint8_t col, uint8_t len)
{
if (row > 2) return 0;
if (len == 1) {
if (col > 7) return 0;
return (BS_BitH(bitmap, row, col) == 0);
} else {
if (col > 6) return 0;
return (BS_BitH(bitmap, row, col) == 0 && BS_BitH(bitmap, row, col+1) ==
0);
}
}
// Writes a boat into the selected player's bitmap.
void BS_PlaceBoat(uint8_t p, uint8_t map_h, uint8_t row, uint8_t col, uint8_t len)
{
if (map_h) {
BS_SetBitH(&player[p].boat_h, row, col);
if (len == 2) BS_SetBitH(&player[p].boat_h, row, col+1);
} else {
BS_SetBitV(&player[p].boat_v, row, col);
if (len == 2) BS_SetBitV(&player[p].boat_v, 1, col);
}
player[p].boats_remaining += len;
}
// Marks a shot on the other player's board and returns 1 if it hits.
uint8_t BS_Shoot(uint8_t shooter, uint8_t map_h, uint8_t row, uint8_t col)
{
uint8_t target = 1 - shooter;
if (map_h) {
if (BS_BitH(player[target].shot_h, row, col)) return 0;
BS_SetBitH(&player[target].shot_h, row, col);
if (BS_BitH(player[target].boat_h, row, col)) {
player[target].boats_remaining--;
return 1;
}
} else {
if (BS_BitV(player[target].shot_v, row, col)) return 0;
BS_SetBitV(&player[target].shot_v, row, col);
if (BS_BitV(player[target].boat_v, row, col)) {
player[target].boats_remaining--;
return 1;
}
}
return 0;
}
uint8_t BS_CheckWin(uint8_t target_player)
{
return (player[target_player].boats_remaining == 0);
}
static uint8_t BS_VertRowFromCursor(void)
{
/* The display has 3 cursor levels, but only 2 vertical-segment rows. */
if (cursor.y == 0) {
return 0;
} else {
return 1;
}
}
static uint8_t BS_VertColFromCursor(void)
{
return (cursor.x * 2) + cursor_side; // 0-15
}
static uint8_t BS_VertDigitFromCol(uint8_t col)
{
return col / 2; // 0-7
}
static uint8_t BS_VertSideFromCol(uint8_t col)
{
return col % 2; // 0 = left, 1 = right
}
static uint8_t BS_HorizMask(uint8_t y)
{
if (y == 0) return 0x01; // top segment
if (y == 1) return 0x40; // middle segment
return 0x08; // bottom segment
}
static uint8_t BS_VertMask(uint8_t row, uint8_t side)
{
/* Pick the correct left/right vertical segment for this digit. */
if (side == 0) {
if (row == 0) return 0x20; // upper-left
else return 0x10; // lower-left
} else {
if (row == 0) return 0x02; // upper-right
else return 0x04; // lower-right
}
}
static void BS_AddSegment(uint8_t digit, uint8_t mask, uint8_t bright)
{
if (digit >= DISP_DIGITS) return;
if (bright >= PWM_STEPS) {
seg_full[digit] |= mask;
} else {
seg_dim[digit] |= mask;
}
seg_buf[digit] = seg_full[digit] | seg_dim[digit];
if (bright > brightness[digit]) {
brightness[digit] = bright;
}
}
void BS_BuildDisplay(void)
{
uint8_t d;
uint8_t row;
uint8_t cursor_digit;
for (d = 0; d < DISP_DIGITS; d++) {
disp_buf[d] = SPACE;
seg_buf[d] = 0;
seg_full[d] = 0;
seg_dim[d] = 0;
brightness[d] = 0;
}
if (game_state == STATE_TITLE || game_state == STATE_GAME_OVER)
return; /* marquee handles display */
uint8_t p = active_player;
uint8_t opponent = 1 - p;
if (game_state == STATE_P1_PLACE || game_state == STATE_P2_PLACE) {
/* Placement view: show the current player's boats. */
// Bounds and overlap check for horizontal boats.s are stored as 3 rows by
for (row = 0; row < 3; row++) {
for (d = 0; d < 8; d++) {
if (BS_BitH(player[p].boat_h, row, d)) {
BS_AddSegment(7 - d, BS_HorizMask(row), PWM_STEPS);
}
}
}
// Bounds and overlap check for vertical boats.s use the left/right sides
for (row = 0; row < 2; row++) {
for (d = 0; d < 16; d++) {
if (BS_BitV(player[p].boat_v, row, d)) {
uint8_t digit = BS_VertDigitFromCol(d);
uint8_t side = BS_VertSideFromCol(d);
BS_AddSegment(7 - digit, BS_VertMask(row, side), PWM_STEPS);
}
}
}
} else {
/* Shooting view: show this player's shots on the other board. */
// Hits are full-bright. Misses are drawn dim.
for (row = 0; row < 3; row++) {
for (d = 0; d < 8; d++) {
uint8_t shot = BS_BitH(player[opponent].shot_h, row, d);
uint8_t boat = BS_BitH(player[opponent].boat_h, row, d);
if (shot && boat) {
BS_AddSegment(7 - d, BS_HorizMask(row), PWM_STEPS);
} else if (shot) {
/* Middle segment is the miss marker. Decimal point was too
messy here. */
BS_AddSegment(7 - d, 0x40, PWM_STEPS / 2);
}
}
}
// Shoot a vertical segment.s
for (row = 0; row < 2; row++) {
for (d = 0; d < 16; d++) {
uint8_t shot = BS_BitV(player[opponent].shot_v, row, d);
uint8_t boat = BS_BitV(player[opponent].boat_v, row, d);
if (shot) {
uint8_t digit = BS_VertDigitFromCol(d);
uint8_t side = BS_VertSideFromCol(d);
if (boat) {
BS_AddSegment(7 - digit, BS_VertMask(row, side),
PWM_STEPS);
} else {
BS_AddSegment(7 - digit, 0x40, PWM_STEPS / 2);
}
}
}
}
}
/* Add the blinking cursor last so it sits on top of the board. */
if (cursor.visible) {
if (cursor.map_sel == 0) {
cursor_digit = 7 - cursor.x;
BS_AddSegment(cursor_digit, BS_HorizMask(cursor.y), PWM_STEPS);
} else {
uint8_t vrow = BS_VertRowFromCursor();
cursor_digit = 7 - cursor.x;
BS_AddSegment(cursor_digit, BS_VertMask(vrow, cursor_side), PWM_STEPS);
}
}
/* Raw segment mode is used below, so the normal char buffer stays blank. */
for (d = 0; d < DISP_DIGITS; d++) {
disp_buf[d] = SPACE;
}
}
/* TIM7 runs at 1 kHz. Scan one of the eight digits on each interrupt. */
void BS_DisplayISR(void)
{
    static uint8_t scan_digit = 0;
    static uint8_t scan_count = 0;
    static uint8_t dim_visible = 1;
    uint8_t raw_out;

    /* Update the game display once per complete eight-digit scan. */
    if (scan_digit == 0) {
        scan_count++;
        if (scan_count >= BLINK_HALF) {
            scan_count = 0;
            cursor.visible = !cursor.visible;
            dim_visible = !dim_visible;
        }

        if (game_state != STATE_TITLE && game_state != STATE_GAME_OVER) {
            BS_BuildDisplay();
        }
    }

    if (game_state == STATE_TITLE || game_state == STATE_GAME_OVER) {
        /* The SysTick handler updates disp_buf; TIM7 alone drives the LEDs. */
        Seven_Segment_Digit(scan_digit, disp_buf[scan_digit], 0);
    } else {
        raw_out = seg_full[scan_digit];
        if (dim_visible) {
            raw_out |= seg_dim[scan_digit];
        }
        Seven_Segment_Raw(scan_digit, raw_out);
    }

    scan_digit++;
    if (scan_digit >= DISP_DIGITS) {
        scan_digit = 0;
    }
}

void BS_LoadSong(void)
{
int t = 2000;
/* SPLASH (miss) */
Song[0] = (Music){ G3, quarter, t, t/8, 0 };
Song[1] = (Music){ E3, quarter, t, t/8, 0 };
Song[2] = (Music){ C3, quarter, t, t/8, 0 };
Song[3] = (Music){ rest, quarter, t, 0, 1 };
/* BOOM (hit) */
Song[4] = (Music){ A2, _8th, t, t/16, 0 };
Song[5] = (Music){ E2, _8th, t, t/16, 0 };
Song[6] = (Music){ C2, quarter, t, t/8, 0 };
Song[7] = (Music){ rest, quarter, t, 0, 1 };
/* WIN — Anchors Aweigh opening */
Song[8] = (Music){ G4, quarter, t, t/8, 0 };
Song[9] = (Music){ C5, quarter, t, t/8, 0 };
Song[10] = (Music){ E5, _8th, t, t/16, 0 };
Song[11] = (Music){ G5, _8th, t, t/16, 0 };
Song[12] = (Music){ C5, quarter, t, t/8, 0 };
Song[13] = (Music){ E5, quarter, t, t/8, 0 };
Song[14] = (Music){ G5, half, t, t/4, 0 };
Song[15] = (Music){ E5, quarter, t, t/8, 0 };
Song[16] = (Music){ C5, quarter, t, t/8, 0 };
Song[17] = (Music){ G4, quarter, t, t/8, 0 };
Song[18] = (Music){ E4, quarter, t, t/8, 0 };
Song[19] = (Music){ G4, half, t, t/4, 0 };
Song[20] = (Music){ C5, quarter, t, t/8, 0 };
Song[21] = (Music){ E5, quarter, t, t/8, 0 };
Song[22] = (Music){ G5, whole, t, t/2, 0 };
Song[23] = (Music){ rest, quarter, t, 0, 1 };
}
void BS_PlaySFX(uint8_t sfx_start, uint8_t sfx_len)
{
(void)sfx_len;
INDEX = sfx_start;
COUNT = 0;
TONE = 0;
Save_Note = Song[sfx_start].note;
Music_ON = 1;
}
uint16_t ADC_Read(uint8_t channel)
{
ADC1->SMPR2 &= ~(0x7 << (channel * 3));
ADC1->SMPR2 |= (0x4 << (channel * 3));
ADC1->SQR3 = channel & 0x0F;
ADC1->CR2 |= ADC_CR2_SWSTART;
while (!(ADC1->SR & ADC_SR_EOC));
return (uint16_t)(ADC1->DR & 0x0FFF);
}
static uint8_t btn_state[8] = {0};
uint8_t Button_Read(uint8_t pin)
{
uint8_t pressed = 0;
if (pin == 0) {
// PC0 toggle map button
pressed = (GPIOC->IDR & (1 << 0)) == 0;
}
else if (pin == 1) {
// PC1 place/shoot button
pressed = (GPIOC->IDR & (1 << 1)) == 0;
}
if (pressed && !btn_state[pin]) {
btn_state[pin] = 1;
return 1;
}
if (!pressed) {
btn_state[pin] = 0;
}
return 0;
}
static void WaitButtonRelease(uint8_t pin)
{
(void)pin;
}
// Clear one player's boats, shots, and health count.
static void BS_InitPlayer(uint8_t p)
{
player[p].boat_v = 0;
player[p].boat_h = 0;
player[p].shot_v = 0;
player[p].shot_h = 0;
player[p].boats_remaining = 0;
}
// Reset cursor position and the boat counts for placement.
static void BS_InitCursor(void)
{
cursor.x = 0;
cursor.y = 0;
cursor.map_sel = 0;
cursor.visible = 1;
cursor.blink_cnt = 0;
cursor.placing_size = 1;
cursor.boats_single = 3;
cursor.boats_double = 2;
}
static void BS_ReadCursor(void)
{
static uint8_t last_x = 0;
static uint8_t last_y = 0;
static uint8_t last_side = 0;
uint16_t adc_x = ADC_Read(2); // PA2 = X pot
uint16_t adc_y = ADC_Read(3); // PA3 = Y pot
uint8_t new_x;
uint8_t new_y;
uint8_t new_side = 0;
// Y pot is split into top/middle/bottom display levels.
new_y = (uint8_t)((adc_y * 3) / 4096);
if (new_y > 2) new_y = 2;
if (cursor.map_sel == 0) {
// Horizontal mode has one selectable spot per digit.
new_x = (uint8_t)((adc_x * 8) / 4096);
if (new_x > 7) new_x = 7;
new_side = 0;
} else {
// Vertical mode can select left or right side of a digit.
uint8_t raw16 = (uint8_t)((adc_x * 16) / 4096);
if (raw16 > 15) raw16 = 15;
new_x = raw16 / 2;
new_side = raw16 % 2;
}
/* Keep the last readings separate so the cursor does not jump mid-update. */
last_x = new_x;
last_y = new_y;
last_side = new_side;
cursor.x = last_x;
cursor.y = last_y;
cursor_side = last_side;
}
static uint8_t BS_PositionOccupied(uint8_t p, uint8_t map_h, uint8_t row, uint8_t
col)
{
if (map_h) {
// Only check the matching bitmap; horizontal and vertical do not overlap.
return BS_BitH(player[p].boat_h, row, col);
} else {
// Same idea for vertical boat spots.
return BS_BitV(player[p].boat_v, row, col);
}
}
static uint8_t BS_CanPlaceBoat(uint8_t p, uint8_t map_h, uint8_t row, uint8_t col,
uint8_t len)
{
if (map_h) {
// Bounds and overlap check for horizontal boats.
if (row > 2) return 0;
if (len == 1) {
if (col > 7) return 0;
return !BS_PositionOccupied(p, 1, row, col);
} else {
if (col > 6) return 0;
if (BS_PositionOccupied(p, 1, row, col)) return 0;
if (BS_PositionOccupied(p, 1, row, col + 1)) return 0;
return 1;
}
} else {
// Bounds and overlap check for vertical boats.
if (col > 15) return 0;
if (len == 1) {
if (row > 1) return 0;
return !BS_PositionOccupied(p, 0, row, col);
} else {
// A size-2 vertical boat uses both vertical rows in the same column.
if (row != 0) return 0;
if (BS_PositionOccupied(p, 0, 0, col)) return 0;
if (BS_PositionOccupied(p, 0, 1, col)) return 0;
return 1;
}
}
}
// Runs one player's whole boat placement turn.
static void BS_PlacementLoop(uint8_t p)
{
BS_InitCursor();
while (cursor.boats_single > 0 || cursor.boats_double > 0) {
cursor.placing_size = (cursor.boats_single > 0) ? 1 : 2;
BS_ReadCursor();
BS_BuildDisplay();
/* PC0 switches between horizontal and vertical segment maps. */
if (Button_Read(0)) {
cursor.map_sel = !cursor.map_sel;
cursor.y = 0;
row_select = 0;
BS_BuildDisplay();
WaitButtonRelease(0);
}
/* PC1 tries to place the current boat at the cursor. */
if (Button_Read(1)) {
uint8_t placed = 0;
if (cursor.map_sel == 0) {
if (BS_CanPlaceBoat(p, 1, cursor.y, cursor.x,
cursor.placing_size)) {
BS_PlaceBoat(p, 1, cursor.y, cursor.x, cursor.placing_size);
placed = 1;
}
} else {
uint8_t vrow = BS_VertRowFromCursor();
uint8_t vcol = BS_VertColFromCursor();
if (BS_CanPlaceBoat(p, 0, vrow, vcol, cursor.placing_size)) {
BS_PlaceBoat(p, 0, vrow, vcol, cursor.placing_size);
placed = 1;
}
}
if (placed) {
if (cursor.placing_size == 1) cursor.boats_single--;
else cursor.boats_double--;
cursor.visible = 1;
cursor.blink_cnt = 0;
BS_PlaySFX(SFX_SPLASH_START, SFX_SPLASH_LEN);
}
WaitButtonRelease(1);
BS_BuildDisplay();
}
}
}
// Runs one shot for the current player.
static uint8_t BS_ShootingLoop(uint8_t shooter)
{
BS_ReadCursor();
BS_BuildDisplay();
while (!Button_Read(1)) {
if (Button_Read(0)) {
cursor.map_sel = !cursor.map_sel;
cursor.y = 0;
row_select = 0;
BS_BuildDisplay();
WaitButtonRelease(0);
}
BS_ReadCursor();
BS_BuildDisplay();
HAL_Delay(50);
}
WaitButtonRelease(1);
uint8_t shot_row;
uint8_t shot_col;
uint8_t shot_map_h;
if (cursor.map_sel == 0) {
// Shoot a horizontal segment.
shot_row = cursor.y;
shot_col = cursor.x;
shot_map_h = 1;
} else {
// Shoot a vertical segment.
shot_row = BS_VertRowFromCursor();
shot_col = BS_VertColFromCursor();
shot_map_h = 0;
}
uint8_t hit = BS_Shoot(shooter, shot_map_h, shot_row, shot_col);
if (hit) {
BS_PlaySFX(SFX_BOOM_START, SFX_BOOM_LEN);
BS_SetMessage(hit_msg, sizeof(hit_msg));
HAL_Delay(1500);
BS_StopMessage();
} else {
BS_PlaySFX(SFX_SPLASH_START, SFX_SPLASH_LEN);
BS_SetMessage(miss_msg, sizeof(miss_msg));
HAL_Delay(1500);
BS_StopMessage();
}
BS_BuildDisplay();
return hit;
}
/**
* @brief The application entry point.
* @retval int
*/
int main(void)
{
/* USER CODE BEGIN 1 */
uint8_t i;
/* USER CODE END 1 */
/* MCU Configuration--------------------------------------------------------*/
/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
HAL_Init();
/* USER CODE BEGIN Init */
/* USER CODE END Init */
/* Configure the system clock */
SystemClock_Config();
/* USER CODE BEGIN SysInit */
/* USER CODE END SysInit */
/* Initialize all configured peripherals */
MX_GPIO_Init();
//MX_I2C1_Init();
//MX_I2S3_Init();
//MX_SPI1_Init();
//MX_USB_HOST_Init();
MX_TIM7_Init();
/* USER CODE BEGIN 2 */
/*** Board I/O setup used by the game. ***/
GPIOD->MODER = 0x55555555; // Port D LEDs/output lines
GPIOA->MODER |= 0x000000FF; // PA0-PA3 analog inputs
GPIOC->MODER &= ~((0x3 << 0) | (0x3 << 2)); // PC0/PC1 buttons
GPIOC->PUPDR &= ~((0x3 << 0) | (0x3 << 2));
GPIOC->PUPDR |= ((0x1 << 0) | (0x1 << 2)); // use pull-ups, buttons read
GPIOE->MODER |= 0x55555555; // Port E drives display hardware
GPIOE->ODR = 0xFFFF; // start display lines high
/*** ADC1 reads the two potentiometers. ***/
RCC->APB2ENR |= 1<<8; // ADC1 clock
ADC1->SMPR2 |= 1; // sample time
ADC1->CR2 |= 1; // turn ADC on
/*** CRC clock is needed by some STM32 library code. ***/
RCC->AHB1ENR |= (1 << 12);
/**********************************************************************************
*******************
These commands are handled as part of the MX_TIM7_Init() function and don't need
to be enabled
RCC->AHB1ENR |= 1<<5; // Enable clock for timer 7
__enable_irq(); // Enable interrupts
NVIC_EnableIRQ(TIM7_IRQn); // Enable Timer 7 Interrupt in the NVIC controller
***********************************************************************************
********************/
// Configure TIM7 for a 1 kHz update rate
TIM7->CR1 = 0;
TIM7->PSC = 8399;
TIM7->ARR = 9;
TIM7->CNT = 0;

// Clear any pending update flag
TIM7->SR = 0;

// Enable update interrupt
TIM7->DIER = TIM_DIER_UIE;

// Enable TIM7 interrupt in NVIC
NVIC_EnableIRQ(TIM7_IRQn);

// Start timer
__enable_irq();
TIM7->CR1 = TIM_CR1_CEN;

BS_LoadSong();
game_state = STATE_TITLE;
BS_SetMessage(title_msg, sizeof(title_msg));
HAL_Delay(4000);
BS_StopMessage();
for (i = 0; i < DISP_DIGITS; i++) Seven_Segment_Digit(i, SPACE, 0);
/* USER CODE END 2 */
/* Infinite loop */
/* USER CODE BEGIN WHILE */
while (1) {
BS_InitPlayer(0);
BS_InitPlayer(1);
// Player 1 hides their boats first.
game_state = STATE_P1_PLACE;
active_player = 0;
BS_SetMessage(p1_msg, sizeof(p1_msg));
HAL_Delay(2000);
BS_StopMessage();
BS_SetMessage(place_msg, sizeof(place_msg));
HAL_Delay(2000);
BS_StopMessage();
BS_PlacementLoop(0);
// Blank the board before handing it over.
for (i = 0; i < DISP_DIGITS; i++) Seven_Segment_Digit(i, SPACE, 0);
HAL_Delay(500);
// Player 2 places the same set of boats.
game_state = STATE_P2_PLACE;
active_player = 1;
BS_SetMessage(p2_msg, sizeof(p2_msg));
HAL_Delay(2000);
BS_StopMessage();
BS_SetMessage(place_msg, sizeof(place_msg));
HAL_Delay(2000);
BS_StopMessage();
BS_PlacementLoop(1);
// Take turns shooting until somebody has no boat segments left.
while (1) {
// Player 1 turn.
game_state = STATE_P1_SHOOT;
active_player = 0;
BS_SetMessage(p1_msg, sizeof(p1_msg));
HAL_Delay(1500);
BS_StopMessage();
BS_InitCursor();
row_select = 0;
BS_BuildDisplay();
BS_ShootingLoop(0);
if (BS_CheckWin(1)) {
game_state = STATE_GAME_OVER;
BS_PlaySFX(SFX_WIN_START, SFX_WIN_LEN);
BS_SetMessage(p1win_msg, sizeof(p1win_msg));
HAL_Delay(8000);
BS_StopMessage();
break;
}
// Player 2 turn.
game_state = STATE_P2_SHOOT;
active_player = 1;
for (i = 0; i < DISP_DIGITS; i++) Seven_Segment_Digit(i, SPACE, 0);
HAL_Delay(300);
BS_SetMessage(p2_msg, sizeof(p2_msg));
HAL_Delay(1500);
BS_StopMessage();
BS_InitCursor();
row_select = 0;
BS_BuildDisplay();
BS_ShootingLoop(1);
if (BS_CheckWin(0)) {
game_state = STATE_GAME_OVER;
BS_PlaySFX(SFX_WIN_START, SFX_WIN_LEN);
BS_SetMessage(p2win_msg, sizeof(p2win_msg));
HAL_Delay(8000);
BS_StopMessage();
break;
}
}
// Show title again, then start a fresh game.
HAL_Delay(1000);
BS_SetMessage(title_msg, sizeof(title_msg));
HAL_Delay(3000);
BS_StopMessage();
}
} // Main End
/**
* @brief System Clock Configuration
* @retval None
*/
void SystemClock_Config(void)
{
RCC_OscInitTypeDef RCC_OscInitStruct = {0};
RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
/** Configure the main internal regulator output voltage
*/
__HAL_RCC_PWR_CLK_ENABLE();
__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
/** Initializes the RCC Oscillators according to the specified parameters
* in the RCC_OscInitTypeDef structure.
*/
RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
RCC_OscInitStruct.HSEState = RCC_HSE_ON;
RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
RCC_OscInitStruct.PLL.PLLM = 8;
RCC_OscInitStruct.PLL.PLLN = 336;
RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
RCC_OscInitStruct.PLL.PLLQ = 7;
if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
{
Error_Handler();
}
/** Initializes the CPU, AHB and APB buses clocks
*/
RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
{
Error_Handler();
}
}
/**
* @brief TIM7 Initialization Function
* @param None
* @retval None
*/
static void MX_TIM7_Init(void)
{
/* USER CODE BEGIN TIM7_Init 0 */
/* USER CODE END TIM7_Init 0 */
TIM_MasterConfigTypeDef sMasterConfig = {0};
/* USER CODE BEGIN TIM7_Init 1 */
/* USER CODE END TIM7_Init 1 */
htim7.Instance = TIM7;
htim7.Init.Prescaler = 0;
htim7.Init.CounterMode = TIM_COUNTERMODE_UP;
htim7.Init.Period = 65535;
htim7.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
if (HAL_TIM_Base_Init(&htim7) != HAL_OK)
{
Error_Handler();
}
sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
if (HAL_TIMEx_MasterConfigSynchronization(&htim7, &sMasterConfig) != HAL_OK)
{
Error_Handler();
}
/* USER CODE BEGIN TIM7_Init 2 */
/* USER CODE END TIM7_Init 2 */
}
/**
* @brief GPIO Initialization Function
* @param None
* @retval None
*/
static void MX_GPIO_Init(void)
{
GPIO_InitTypeDef GPIO_InitStruct = {0};
/* GPIO Ports Clock Enable */
__HAL_RCC_GPIOE_CLK_ENABLE();
__HAL_RCC_GPIOC_CLK_ENABLE();
__HAL_RCC_GPIOH_CLK_ENABLE();
__HAL_RCC_GPIOA_CLK_ENABLE();
__HAL_RCC_GPIOB_CLK_ENABLE();
__HAL_RCC_GPIOD_CLK_ENABLE();
/*Configure GPIO pin Output Level */
HAL_GPIO_WritePin(CS_I2C_SPI_GPIO_Port, CS_I2C_SPI_Pin, GPIO_PIN_RESET);
/*Configure GPIO pin Output Level */
HAL_GPIO_WritePin(OTG_FS_PowerSwitchOn_GPIO_Port, OTG_FS_PowerSwitchOn_Pin,
GPIO_PIN_SET);
/*Configure GPIO pin Output Level */
HAL_GPIO_WritePin(GPIOD, LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin
|Audio_RST_Pin, GPIO_PIN_RESET);
/*Configure GPIO pin : CS_I2C_SPI_Pin */
GPIO_InitStruct.Pin = CS_I2C_SPI_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
GPIO_InitStruct.Pull = GPIO_NOPULL;
GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
HAL_GPIO_Init(CS_I2C_SPI_GPIO_Port, &GPIO_InitStruct);
/*Configure GPIO pin : OTG_FS_PowerSwitchOn_Pin */
GPIO_InitStruct.Pin = OTG_FS_PowerSwitchOn_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
GPIO_InitStruct.Pull = GPIO_NOPULL;
GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
HAL_GPIO_Init(OTG_FS_PowerSwitchOn_GPIO_Port, &GPIO_InitStruct);
/*Configure GPIO pin : PDM_OUT_Pin */
GPIO_InitStruct.Pin = PDM_OUT_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
GPIO_InitStruct.Pull = GPIO_NOPULL;
GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
GPIO_InitStruct.Alternate = GPIO_AF5_SPI2;
HAL_GPIO_Init(PDM_OUT_GPIO_Port, &GPIO_InitStruct);
/*Configure GPIO pin : B1_Pin */
GPIO_InitStruct.Pin = B1_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_EVT_RISING;
GPIO_InitStruct.Pull = GPIO_NOPULL;
HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);
/*Configure GPIO pin : BOOT1_Pin */
GPIO_InitStruct.Pin = BOOT1_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
GPIO_InitStruct.Pull = GPIO_NOPULL;
HAL_GPIO_Init(BOOT1_GPIO_Port, &GPIO_InitStruct);
/*Configure GPIO pin : CLK_IN_Pin */
GPIO_InitStruct.Pin = CLK_IN_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
GPIO_InitStruct.Pull = GPIO_NOPULL;
GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
GPIO_InitStruct.Alternate = GPIO_AF5_SPI2;
HAL_GPIO_Init(CLK_IN_GPIO_Port, &GPIO_InitStruct);
/*Configure GPIO pins : LD4_Pin LD3_Pin LD5_Pin LD6_Pin
Audio_RST_Pin */
GPIO_InitStruct.Pin = LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin
|Audio_RST_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
GPIO_InitStruct.Pull = GPIO_NOPULL;
GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
/*Configure GPIO pin : OTG_FS_OverCurrent_Pin */
GPIO_InitStruct.Pin = OTG_FS_OverCurrent_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
GPIO_InitStruct.Pull = GPIO_NOPULL;
HAL_GPIO_Init(OTG_FS_OverCurrent_GPIO_Port, &GPIO_InitStruct);
/*Configure GPIO pin : MEMS_INT2_Pin */
GPIO_InitStruct.Pin = MEMS_INT2_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_EVT_RISING;
GPIO_InitStruct.Pull = GPIO_NOPULL;
HAL_GPIO_Init(MEMS_INT2_GPIO_Port, &GPIO_InitStruct);
}
/* USER CODE BEGIN 4 */
/* USER CODE END 4 */
/**
* @brief This function is executed in case of error occurrence.
* @retval None
*/
void Error_Handler(void)
{
/* USER CODE BEGIN Error_Handler_Debug */
/* User can add his own implementation to report the HAL error return state */
__disable_irq();
while (1)
{
}
/* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
* @brief Reports the name of the source file and the source line number
* where the assert_param error has occurred.
* @param file: pointer to the source file name
* @param line: assert_param error line source number
* @retval None
*/
void assert_failed(uint8_t *file, uint32_t line)
{
/* USER CODE BEGIN 6 */
(void)file; (void)line;
/* User can add his own implementation to report the file name and line number,
ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
/* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
