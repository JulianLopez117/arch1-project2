#include <msp430.h>
#include "libTimer.h"
#include "buzzer.h"

#define GREEN_LED BIT0                  
#define RED_LED   BIT6                  
#define LEDS      (GREEN_LED | RED_LED)
#define BUTTONS   (BIT0 | BIT1 | BIT2 | BIT3)  

enum { S_IDLE, S_SHOW, S_INPUT, S_WIN, S_LOSE };
enum { EV_START, EV_SHOW_DONE, EV_LEVEL_CLEAR, EV_MISS_RETRY,
       EV_GAME_WON, EV_GAME_LOST, EV_RESTART };

extern unsigned char next_state(unsigned char state, unsigned char event);

#define MAX_LEVEL  5
#define MAX_MISSES 3

static const unsigned short buttonTone[4] = {3824, 3035, 2551, 1910}; 
#define FAST_BEEP 800    
#define BEEP      1000   
#define WIN_TONE  500    
#define LOSE_TONE 4000   

static unsigned char state = S_IDLE;
static unsigned char seq[MAX_LEVEL];    
static unsigned char level;             
static unsigned char inputPos;          
static unsigned char misses;            
static unsigned int  rnd;               
static unsigned int  ticks;            
static unsigned int  holdTimer;         
static unsigned char debounce;

static unsigned char greenOn;
static unsigned char redLevel;

#define QMAX 48
static unsigned short qPer[QMAX];
static unsigned char  qDur[QMAX];
static unsigned char  qLen, qPos, qTimer;

static void tone(unsigned short period)
{
  if (period) {
    buzzer_set_period(period);
    P2SEL |= BIT6;                 
  } else {
    P2SEL &= ~BIT6;                
    P2OUT &= ~BIT6;
  }
}

static int q_done(void) { return qPos >= qLen; }

static void q_add(unsigned short period, unsigned char duration)
{
  if (q_done()) { qPos = qLen = 0; }   
  if (qLen >= QMAX) return;
  qPer[qLen] = period;
  qDur[qLen] = duration;
  qLen++;
}

static void q_tick(void)               
{
  if (q_done()) return;
  if (qTimer == 0) {                   
    tone(qPer[qPos]);
    qTimer = qDur[qPos];
  }
  if (--qTimer == 0) {                 
    qPos++;
    if (q_done()) tone(0);
  }
}

static void make_sequence(void)
{
  unsigned char i;
  for (i = 0; i < MAX_LEVEL; i++) {
    rnd = rnd * 25173u + 13849u;
    seq[i] = (rnd >> 9) & 3;
  }
}

static void jingle(unsigned short last)   
{
  q_add(0, 25);
  q_add(BEEP, 50);  q_add(0, 25);
  q_add(BEEP, 50);  q_add(0, 25);
  q_add(last, 150);
}

static void enter(unsigned char s)
{
  unsigned char i;
  state = s;
  switch (s) {
  case S_IDLE:                         
    misses = 0; level = 1;
    redLevel = 0; greenOn = 1;
    break;
  case S_SHOW:                         
    greenOn = 1;
    redLevel = misses;                 
    q_add(0, 60);
    for (i = 0; i < level; i++) { q_add(FAST_BEEP, 6); q_add(0, 6); }
    q_add(0, 100);
    for (i = 0; i < level; i++) { q_add(buttonTone[seq[i]], 75); q_add(0, 25); }
    break;
  case S_INPUT:                        
    greenOn = 0;
    inputPos = 0;
    break;
  case S_WIN:
    greenOn = 1; redLevel = 0; holdTimer = 0;
    jingle(WIN_TONE);
    break;
  case S_LOSE:
    greenOn = 0; redLevel = 4; holdTimer = 0;   
    jingle(LOSE_TONE);
    break;
  }
}

static void go(unsigned char event)
{
  unsigned char n = next_state(state, event);
  if (n != state) enter(n);
}

static void button_pressed(unsigned char b)
{
  switch (state) {
  case S_IDLE:
    rnd = ticks;                       
    make_sequence();
    go(EV_START);
    break;
  case S_INPUT:
    q_add(buttonTone[b], 40);          
    if (b == seq[inputPos]) {
      if (++inputPos == level) {       
        if (level == MAX_LEVEL) go(EV_GAME_WON);
        else { level++; go(EV_LEVEL_CLEAR); }
      }
    } else {
      if (++misses >= MAX_MISSES) go(EV_GAME_LOST);
      else go(EV_MISS_RETRY);          
    }
    break;
  default:                             
    break;
  }
}

int main(void)
{
  configureClocks();
  buzzer_init();                       

  P1DIR |= LEDS;
  P1OUT &= ~LEDS;

  P2DIR &= ~BUTTONS;                   
  P2REN |= BUTTONS;                    
  P2OUT |= BUTTONS;
  P2IES |= BUTTONS;                    
  P2IFG &= ~BUTTONS;
  P2IE  |= BUTTONS;

  tone(0);
  enter(S_IDLE);
  enableWDTInterrupts();
  or_sr(0x18);                         
  return 0;
}

void
__interrupt_vec(WDT_VECTOR) WDT()      
{
  ticks++;
  if (debounce) debounce--;
  q_tick();

  if (state == S_SHOW && q_done())
    go(EV_SHOW_DONE);
  else if ((state == S_WIN || state == S_LOSE) && q_done() && ++holdTimer >= 500)
    go(EV_RESTART);                    

  if (greenOn) P1OUT |= GREEN_LED; else P1OUT &= ~GREEN_LED;
  if ((ticks & 3) < redLevel) P1OUT |= RED_LED; else P1OUT &= ~RED_LED;
}

void
__interrupt_vec(PORT2_VECTOR) Port_2()
{
  unsigned char flags = P2IFG & BUTTONS;
  P2IFG &= ~BUTTONS;                   
  if (flags && !debounce) {
    unsigned char b;
    debounce = 12;                     
    for (b = 0; b < 4; b++)
      if (flags & (1 << b)) { button_pressed(b); break; }
  }
}
