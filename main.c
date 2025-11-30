#include "led.h"
#include "gps.h"
#include "tm4c123gh6pm.h"

#define STCTRL               (*((volatile uint32_t *)0xE000E010))
#define STRELOAD             (*((volatile uint32_t *)0xE000E014))
#define STCURRENT            (*((volatile uint32_t *)0xE000E018))

#define ENABLE   1
#define CLK_SRC (1<<2)
#define COUNT   (1<<16)

void Systic_Run(uint32_t time)
{
    STRELOAD          = time;
    STCTRL           |= CLK_SRC;
    STCTRL      |= ENABLE;
    while ((STCTRL & COUNT) == 0);
    STCTRL      &= ~ENABLE;
    STCURRENT    = 0;
}

uint8_t distance(float x,float y)
{
    if((x*x + y*y)< 8e-8) return 1;
    else return 0;
}

void main(void)
{
    int8_t color = 0;
    UART2_init();
    UART0_init();
    GPIO_setup();

    char c;
    uint8_t current_state = reading;
    uint8_t blink;
    float diff_longitude,diff_latitude;
    int comma_count =0;
    char store[100];
    float current_longi;
    float current_lati;
    char longi[20];
    char lati[20];
    int fix_index = 0;

    float target_longitude = 74.932624;
    float target_latitude = 15.487635;

    volatile int i,j;
    ledall(WHITE);
    while(1)
    {
        if((GPIO_PORTF_DATA_R & 0x01) == 0)
        {
            if(color == 0)
            {
                ledall(RED);
                target_longitude = 74.933718;
                target_latitude = 15.483274;
            }
            else if(color == 1)
            {
                ledall(GREEN);
                target_longitude = 74.932624;
                target_latitude = 15.482778;
            }
            else if(color == 2)
            {
                ledall(BLUE);
                target_longitude = 74.936940;
                target_latitude = 15.485162;
            }
            else if(color == 3)
            {
                ledall(YELLOW);
                target_longitude = 74.944259;
                target_latitude = 15.486530;
            }
            else if(color == 4)
            {
                ledall(MAGENTA);
                target_longitude = 74.939138;
                target_latitude = 15.483279;
            }
            else if(color == 5)
            {
                ledall(CYAN);
                target_longitude = 74.944169;
                target_latitude = 15.490716;
            }
            else
            {
                {
                    ledall(WHITE);
                    target_longitude = 74.932624;
                    target_latitude = 15.487635;
                }
                color = -1;
            }
            color=color + 1;
        }
        if((GPIO_PORTF_DATA_R & 0x10)==0) break;
        for(i=0;i<200000;i++);
    }
    i = 0;
    while(1){
            switch(current_state){
            case reading :
                c= UART_read();
                        if(c == '\n' || i==100){
                            store[i]='\0';
                            i=0;
                            comma_count=0;
                            if (store[0]=='$' && store[1]=='G' && store[2]=='P' && store[3]=='G' && store[4]=='G' && store[5]=='A'){
                                int k=0;
                                while(store[k]!=  '\0'){
                                    UART_write(store[k]);
                                    k=k+1;
                                }
                                UART_write('\n');
                                UART_write('\r');
                                if(store[fix_index] == '1' || store[fix_index]=='2'){
                                    for( j=0;j<10;j++){
                                        lati[j]=store[j+17];
                                        longi[j]=store[j+31];
                                    }
                                    lati[10] = '\0';
                                    longi[10] = '\0';
                                    current_longi= convert_nmea(longi);
                                    current_lati= convert_nmea(lati);
                                    current_state = compute;
                                }
                                if(store[fix_index] == '0') GPIO_PORTF_DATA_R ^= (1<<2);
                            }
                        }
                        else{
                            store[i]=c;
                            i=i+1;
                            if(c==','){
                                comma_count++;
                                if(comma_count == 6){
                                    fix_index=i;
                                }
                            }
                            if(i==100)
                            {
                                comma_count =0;
                                i=0;
                            }
                        }

                        break;

            case compute:
            {
                diff_longitude = target_longitude - current_longi;
                diff_latitude  = target_latitude - current_lati;
                uint8_t led_light = position (diff_longitude,diff_latitude);
                blink = distance(diff_longitude,diff_latitude);
                if(blink==0)
                {
                    switch(color-1)
                    {
                    case 0:
                        ledPosition(led_light,RED);
                        break;
                    case 1:
                        ledPosition(led_light,GREEN);
                        break;
                    case 2:
                        ledPosition(led_light,BLUE);
                        break;
                    case 3:
                        ledPosition(led_light,YELLOW);
                        break;
                    case 4:
                        ledPosition(led_light,MAGENTA);
                        break;
                    case 5:
                        ledPosition(led_light,CYAN);
                        break;
                    default:
                        ledPosition(led_light,WHITE);
                        break;
                    }
                    current_state = reading;
                }
                else
                {
                    ledall(0,0,0);
                    Systic_Run(1<<23);
                    switch(color-1)
                    {
                    case 0:
                        ledPosition(led_light,RED);
                        break;
                    case 1:
                        ledPosition(led_light,GREEN);
                        break;
                    case 2:
                        ledPosition(led_light,BLUE);
                        break;
                    case 3:
                        ledPosition(led_light,YELLOW);
                        break;
                    case 4:
                        ledPosition(led_light,MAGENTA);
                        break;
                    case 5:
                        ledPosition(led_light,CYAN);
                        break;
                    default:
                        ledPosition(led_light,WHITE);
                        break;
                    }
                    Systic_Run(1<<23);
                    current_state = reading;
                }
            }
                break;

            }
        }
}